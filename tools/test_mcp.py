"""Run with python tools/test_mcp.py PATH_TO_CANDLE against a local simulator."""

import json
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
    def command(self, cmd):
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


def check(executable, server, directory):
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

    def tool_data(name):
        return json.loads(call(name)["content"][0]["text"])

    program = directory / "active.nc"
    program.write_text("G21\nG90\nG1 X10 F100\nM30\n")
    other = directory / "replacement.nc"
    other.write_text("G21\nG1 X99 F100\nM30\n")
    process = subprocess.Popen([
        str(executable), "--no-connect", "--automation-port", str(api_port),
        "--mcp-port", str(mcp_port), "--mcp-allow-motion",
    ])
    try:
        wait_for(lambda: status()["ok"])
        assert request(base + "connect", {
            "transport": "telnet", "protocol": "grbl", "host": "127.0.0.1",
            "tcp_port": server.server_address[1],
        })["ok"]
        wait_for(lambda: status()["ready"] and status()["device_state"] == "Idle")
        for _ in range(2):
            assert not call("status_report")["isError"]
        assert not call("file_load", path=str(program))["isError"]
        assert not call("job_control", action="start")["isError"]
        assert server.waiting.wait(5)
        assert call("file_load", path=str(other))["isError"]
        assert not request(base + "file/open", {"path": str(other)})["ok"]
        assert Path(status()["loaded_file"]) == program
        server.release.set()
        wait_for(lambda: "M30" in server.commands)
        assert "G1 X99 F100" not in server.commands
        wait_for(lambda: tool_data("message_box")["open"])
        assert not call("message_box", accept=True)["isError"]
        wait_for(lambda: tool_data("machine_state")["sender"] == "Stopped")
        assert not call("file_load", path=str(other))["isError"]
        assert Path(status()["loaded_file"]) == other
    finally:
        server.release.set()
        process.kill()
        process.wait()


if __name__ == "__main__":
    if len(sys.argv) != 2 or not __debug__:
        raise SystemExit("Usage: python tools/test_mcp.py PATH_TO_CANDLE")
    with socketserver.ThreadingTCPServer(("127.0.0.1", 0), DelayedController) as server:
        server.plain = False
        server.commands = []
        server.waiting = threading.Event()
        server.release = threading.Event()
        threading.Thread(target=server.serve_forever, daemon=True).start()
        try:
            with tempfile.TemporaryDirectory() as directory:
                check(Path(sys.argv[1]).resolve(), server, Path(directory))
        finally:
            server.shutdown()
    print("MCP and HTTP program replacement checks passed")
