"""Run with python tools/test_mcp.py PATH_TO_CANDLE against a local simulator."""

import json
import os
import select
import socket
import socketserver
import subprocess
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.request
from pathlib import Path

import firmwaresim


class DelayedController(firmwaresim.Handler):
    def send_lines(self, lines, final="ok"):
        super().send_lines(lines, final)
        if self.server.duplicate_ok and final == "ok":
            super().send_lines([])

    def command(self, cmd):
        if cmd in ("G20 G91 G55", "G21 G90 G54"):
            self.mode = cmd
        if cmd == "$G" and hasattr(self, "mode"):
            self.send_lines([f"[GC:G0 {self.mode} G17 G94 M5 M9 T0 F0 S0]"])
            return
        if cmd == "M115":
            self.send_lines(["FIRMWARE_NAME:Marlin 2.1"])
            return
        if cmd == "M114":
            self.send_lines(["X:1.00 Y:2.00 Z:3.00 E:0.00"])
            return
        if cmd in ("G1 X5 F100", "G38.2 Z-1 F10"):
            self.pending = cmd
            return
        if cmd == "$I" and getattr(self, "pending", None) == "G1 X5 F100":
            self.pending = None
            super().command(cmd)
            self.send_lines([])
            return
        if cmd == "$I" and self.server.duplicate_ok:
            # Only a real-time status request can interrupt the print.
            # Ordinary commands may be queued behind the firmware query.
            self.wfile.write(b"[VER:1.1f:]\r\n[OPT:P")
            if select.select([self.request], [], [], 0.15)[0]:
                if b"?" in self.request.recv(1024, socket.MSG_PEEK):
                    self.wfile.write(b"<Idle|MPos:0,0,0>\r\n")
            self.send_lines(["HSW]"])
            return
        if cmd == "$#" and getattr(self, "pending", None) == "G38.2 Z-1 F10":
            self.pending = None
            self.send_lines(["[PRB:0.000,0.000,-0.200:1]"])
        if cmd == "G1 X10 F100":
            self.server.waiting.set()
            if not self.server.release.wait(10):
                return
        self.server.commands.append(cmd)
        super().command(cmd)


def request(url, body=None):
    data = None if body is None else json.dumps(body).encode()
    try:
        reply = urllib.request.urlopen(url, data=data, timeout=5)
    except urllib.error.HTTPError as error:
        reply = error
    with reply:
        return json.load(reply)


def wait_for(condition):
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        try:
            if condition():
                return
        except ConnectionRefusedError:
            pass
        except urllib.error.URLError as error:
            if not isinstance(error.reason, ConnectionRefusedError):
                raise
        time.sleep(0.1)
    raise TimeoutError("Candle did not reach the expected state")


def check(executable, server, directory, connection):
    with socket.socket() as api, socket.socket() as mcp:
        api.bind(("127.0.0.1", 0))
        mcp.bind(("127.0.0.1", 0))
        api_port = api.getsockname()[1]
        mcp_port = mcp.getsockname()[1]
    base = f"http://127.0.0.1:{api_port}/api/v1/"
    endpoint = f"http://127.0.0.1:{mcp_port}/mcp"

    def call(name, **arguments):
        response = request(endpoint, {
            "jsonrpc": "2.0", "id": 1, "method": "tools/call",
            "params": {"name": name, "arguments": arguments},
        })
        return response["result"]

    def status():
        return request(base + "status")

    def tool_data(name, **arguments):
        return json.loads(call(name, **arguments)["content"][0]["text"])

    program = directory / "active.nc"
    program.write_text(";" + "a" * 150 + "\nG21\nG90\nG1 X10 F100\n" + "G1 X11 F100\n" * 20 + "M30\n")
    other = directory / "replacement.nc"
    other.write_text("G21\nG1 X99 F100\nM30\n")
    process = subprocess.Popen([
        str(executable), "--no-connect", "--automation-port", str(api_port),
        "--mcp-port", str(mcp_port), "--mcp-allow-motion",
    ], env={**os.environ, "CANDLE_TEST_SETTINGS_DIR": str(directory)})
    try:
        wait_for(lambda: status()["ok"])
        for setting in ("chkMcpEnabled", "chkMcpAllowMotion"):
            assert tool_data("ui_tree", root=setting)["checked"]
            assert call("ui_set", objectName=setting, value=False)["isError"]
            assert tool_data("ui_tree", root=setting)["checked"]
        assert not request(base + "command", {"gcode": "?"})["ok"]
        assert request(base + "connect", {"protocol": "grbl", **connection})["ok"]
        wait_for(lambda: status()["ready"] and status()["device_state"] == "Idle")
        assert request(base + "arm", {})["armed"]
        assert not request(base + "move", {"x": "invalid", "feed": 20})["ok"]
        assert not request(base + "command", {"gcode": "X" * 127})["ok"]
        assert call("gcode_send", commands=["G21", "X" * 127])["isError"]
        assert not request(base + "disarm", {})["armed"]
        config = status()["connection_config"]
        if server.duplicate_ok:
            assert config["duplicate_ok"] and not config["reset_on_connection"]
            firmware = tool_data("grbl_query", command="$I")
            assert "[OPT:PHSW]" in firmware, firmware
        for _ in range(2):
            assert not call("status_report")["isError"]

        def controller_mode():
            return tool_data("ui_tree", root="lblControllerMode")["text"]

        assert not call("grbl_query", command="$G")["isError"]
        assert controller_mode().endswith("G90 \u00b7 G54")
        assert not call("gcode_send", command="G20 G91 G55", waitMs=1000)["isError"]
        assert controller_mode().endswith("G91 \u00b7 G55")
        assert not call("gcode_send", command="G90.1", waitMs=1000)["isError"]
        assert controller_mode().endswith("G91 \u00b7 G55")
        assert not call("gcode_send", command="G21 G90 G54", waitMs=1000)["isError"]
        assert not call("grbl_query", command="$G")["isError"]
        assert controller_mode().endswith("G90 \u00b7 G54")

        # A print query may finish ahead of a buffered move. Conversely, a
        # standalone PRB belongs to the probe, even with $# pending.
        batch = tool_data('gcode_send', commands=['G21', 'G90'], waitMs=1000)
        assert batch['responded'] and batch['response'] == ['G21 < ok', 'G90 < ok'], batch
        delayed = call("gcode_send", command="G1 X5 F100", waitMs=150)
        assert delayed["isError"] and not json.loads(delayed["content"][0]["text"])["responded"], delayed
        assert any("[VER:" in line for line in tool_data("grbl_query", command="$I"))
        assert not call("gcode_send", command="G38.2 Z-1 F10", waitMs=0)["isError"]
        offsets = tool_data("grbl_query", command="$#")
        assert any("G54" in line for line in offsets)
        assert not any("PRB:" in line for line in offsets)
        oversized = directory / "oversized.nc"
        oversized.write_text("G1 X99 F100\nG1 X1 " + "0" * 130 + "\n")
        assert not call("file_load", path=str(oversized))["isError"]
        assert call("job_control", action="start")["isError"]
        assert tool_data("machine_state")["sender"] == "Stopped"
        assert not call("file_load", path=str(program))["isError"]
        def profile_enabled():
            profile = tool_data("ui_tree", root="cboDeviceProfile")
            assert profile["class"] == "QComboBox" and profile["value"], profile
            return profile.get("enabled", True)

        assert profile_enabled()
        assert not call("job_control", action="start")["isError"]
        assert server.waiting.wait(5)
        assert not profile_enabled()
        assert not request(base + "connect", {"protocol": "marlin", **connection})["ok"]
        assert call("file_load", path=str(other))["isError"]
        assert not request(base + "file/open", {"path": str(other)})["ok"]
        assert Path(status()["loaded_file"]) == program
        assert call("job_control", action="resume")["isError"]
        assert tool_data("machine_state")["sender"] == "Transferring"
        assert not call("job_control", action="pause")["isError"]
        server.release.set()
        wait_for(lambda: tool_data("machine_state")["sender"] == "Paused")
        assert call("job_control", action="pause")["isError"]
        assert tool_data("machine_state")["sender"] == "Paused"
        assert not profile_enabled()
        assert "M30" not in server.commands
        assert not call("job_control", action="resume")["isError"]
        wait_for(lambda: "M30" in server.commands)
        assert server.commands.count("G1 X11 F100") == 20
        assert "G1 X99 F100" not in server.commands
        wait_for(lambda: tool_data("message_box")["open"])
        assert not call("message_box", accept=True)["isError"]
        wait_for(lambda: tool_data("machine_state")["sender"] == "Stopped")
        assert profile_enabled()
        assert not call("file_load", path=str(other))["isError"]
        assert Path(status()["loaded_file"]) == other
        assert request(base + "arm", {})["armed"]
        assert not request(base + "disconnect", {})["armed"]
        assert controller_mode() == "\u2014"
        if connection["transport"] == "telnet":
            server.duplicate_ok = False
            assert request(base + "connect", {"protocol": "marlin", **connection})["ok"]
            wait_for(lambda: status()["ready"] and status()["machine_position"]["z"] == 3)
            assert status()["machine_position"] == {"x": 1, "y": 2, "z": 3}
            assert call("grbl_query", command="$G")["isError"]
            assert not request(base + "move", {"x": 2, "feed": 20})["ok"]
            assert request(base + "disconnect", {})["ok"]
    finally:
        server.release.set()
        process.kill()
        process.wait()


def check_serial(executable):
    import tty
    from types import SimpleNamespace

    master, slave = os.openpty()
    tty.setraw(slave)
    server = SimpleNamespace(plain=False, duplicate_ok=False, commands=[], waiting=threading.Event(),
                             release=threading.Event())
    handler = object.__new__(DelayedController)
    handler.server = server
    handler.wfile = os.fdopen(master, "wb", buffering=0)

    def receive():
        line = bytearray()
        while True:
            try:
                data = os.read(master, 4096)
            except OSError:
                return
            for byte in data:
                if byte == 0x18:
                    handler.banner()
                elif byte == ord("?"):
                    handler.command("?")
                elif byte in (10, 13):
                    if line:
                        handler.command(line.decode("ascii"))
                        line.clear()
                elif byte not in (0x85, 0x21, 0x7e):
                    line.append(byte)

    thread = threading.Thread(target=receive, daemon=True)
    thread.start()
    try:
        with tempfile.TemporaryDirectory() as directory:
            check(executable, server, Path(directory), {
                "transport": "serial", "port": os.ttyname(slave), "baud": 115200,
            })
    finally:
        os.close(slave)
        thread.join(timeout=2)
        handler.wfile.close()


if __name__ == "__main__":
    if len(sys.argv) != 2 or not __debug__:
        raise SystemExit("Usage: python tools/test_mcp.py PATH_TO_CANDLE")
    executable = Path(sys.argv[1]).resolve()
    with socketserver.ThreadingTCPServer(("127.0.0.1", 0), DelayedController) as server:
        server.plain = False
        server.duplicate_ok = True
        server.commands = []
        server.waiting = threading.Event()
        server.release = threading.Event()
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            with tempfile.TemporaryDirectory() as directory:
                check(executable, server, Path(directory), {
                    "transport": "telnet", "host": "127.0.0.1",
                    "tcp_port": server.server_address[1], "duplicate_ok": True,
                    "reset_on_connection": False,
                })
        finally:
            server.shutdown()
    print("Telnet checks passed")
    if sys.platform.startswith("linux") or sys.platform == "darwin":
        check_serial(executable)
        print("Serial checks passed")
