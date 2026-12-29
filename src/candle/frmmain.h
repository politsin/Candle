// This file is a part of "Candle" application.
// Copyright 2015-2021 Hayrullin Denis Ravilevich

#ifndef FRMMAIN_H
#define FRMMAIN_H

#include <QMainWindow>
#include <QSettings>
#include <QTimer>
#include <QBasicTimer>
#include <QStringList>
#include <QList>
#include <QTime>
#include <QDeadlineTimer>
#include <QElapsedTimer>
#include <QMenu>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QProgressDialog>
#ifdef CANDLE_ENABLE_LEGACY_SCRIPTS
#include <QScriptEngine>
#endif
#include <QGroupBox>
#include <QPalette>
#include <QDateTime>
#include <QJsonObject>
#include <exception>
#include <QFuture>

#include "parser/gcodeviewparse.h"

#include "drawers/origindrawer.h"
#include "drawers/gcodedrawer.h"
#include "drawers/tooldrawer.h"
#include "drawers/heightmapborderdrawer.h"
#include "drawers/heightmapgriddrawer.h"
#include "drawers/heightmapinterpolationdrawer.h"
#include "drawers/shaderdrawable.h"
#include "drawers/selectiondrawer.h"
#include "drawers/machineboundsdrawer.h"

#include "tables/gcodetablemodel.h"
#include "tables/heightmaptablemodel.h"

#include "utils/interpolation.h"

#include "styledtoolbutton.h"
#include "sliderbox.h"

#include "frmsettings.h"
#include "frmabout.h"

#include "script/scriptvars.h"
#include "script/scriptapp.h"

#include "settings/storage.h"
#include "settings/storagegroup.h"

#include "connections/connection.h"

#if defined(Q_OS_WIN) && QT_VERSION_MAJOR < 6
    #include <QtWinExtras/QtWinExtras>
    #include "shobjidl.h"
#endif

#include "frmhelp.h"

#include "tablehistorymanager/tablehistorymanager.h"

namespace Ui {
class frmMain;
class frmProgram;
}

class AutomationServer;
class QTcpServer;
class QTcpSocket;
class QPushButton;
class QToolButton;
class QGridLayout;
class QIcon;
class QDockWidget;
class CameraWidget;
class QCheckBox;

struct CommandAttributes {
    int length;
    int consoleIndex;
    int tableIndex;
    QString command;
    QDeadlineTimer deferStatusUntil;

    CommandAttributes() {
    }

    CommandAttributes(int len, int consoleIdx, int tableIdx, QString cmd) {
        length = len;
        consoleIndex = consoleIdx;
        tableIndex = tableIdx;
        command = cmd;
    }
};

struct CommandQueue {
    QString command;
    int tableIndex;
    bool showInConsole;

    CommandQueue() {
    }

    CommandQueue(QString cmd, int idx, bool show) {
        command = cmd;
        tableIndex = idx;
        showInConsole = show;
    }
};

class CancelException : public std::exception {
public:
#ifdef Q_OS_MAC
#undef _GLIBCXX_USE_NOEXCEPT
#define _GLIBCXX_USE_NOEXCEPT _NOEXCEPT
#endif

    const char* what() const throw()
    {
        return "Operation was cancelled by user";
    }
};

class frmMain : public QMainWindow
{
    Q_OBJECT

    friend class ScriptApp;
    friend class ScriptProgram;
    friend class ScriptDevice;
    friend class ScriptSender;
    friend class AutomationTools;

public:
    explicit frmMain(QWidget *parent = 0);
    ~frmMain();
    void configureMcp(quint16 port, bool enabled, bool allowMotion);

signals:
    void responseReceived(QString command, int tableIndex, QString response);
    void statusReceived(QString status);
    void senderStateChanged(int state);
    void deviceStateChanged(int state);
    void settingsAboutToLoad();
    void settingsLoaded();
    void settingsAboutToSave();
    void settingsSaved();
    void settingsAboutToShow();
    void settingsAccepted();
    void settingsRejected();
    void settingsSetByDefault();
    void pluginsLoaded();

private slots:
    void on_actFileNew_triggered();
    void on_actFileOpen_triggered();
    void on_actFileReload_triggered();
    void on_actFileSave_triggered();
    void on_actFileSaveAs_triggered();
    void on_actFileSaveTransformedAs_triggered();
    void on_actRecentClear_triggered();
    void on_actFileExit_triggered();
    void on_actServiceSettings_triggered();
    void on_actHelpAbout_triggered();
    void on_actHelpDocumentation_triggered();
    void on_actJogStepNext_triggered();
    void on_actJogStepPrevious_triggered();
    void on_actJogFeedNext_triggered();
    void on_actJogFeedPrevious_triggered();
    void on_actSpindleSpeedPlus_triggered();
    void on_actSpindleSpeedMinus_triggered();
    void on_actOverrideFeedPlus_triggered();
    void on_actOverrideFeedMinus_triggered();
    void on_actOverrideRapidPlus_triggered();
    void on_actOverrideRapidMinus_triggered();
    void on_actOverrideSpindlePlus_triggered();
    void on_actOverrideSpindleMinus_triggered();
    void on_actViewLockWindows_toggled(bool checked);
    void on_actServiceProfilesCreate_triggered();
    void on_actServiceProfilesDelete_triggered();
    void on_actServiceProfilesImport_triggered();
    void on_actServiceProfilesExport_triggered();

    void on_cmdFileOpen_clicked();
    void on_cmdFileSend_clicked();
    void on_cmdFileSendFromLine_clicked();
    void on_cmdFilePause_clicked(bool checked);
    void on_cmdFileAbort_clicked();
    void on_cmdFileReset_clicked();
    void on_cmdCommandSend_clicked();
    void on_cmdClearConsole_clicked();
    void on_cmdHome_clicked();
    void on_cmdCheck_clicked(bool checked);
    void on_cmdReset_clicked();
    void on_cmdUnlock_clicked();
    void on_cmdHold_clicked(bool checked);
    void on_cmdSleep_clicked();
    void on_cmdDoor_clicked();
    void on_cmdFlood_clicked();
    void on_cmdSpindle_toggled(bool checked);
    void on_cmdSpindle_clicked(bool checked);
    void on_cmdTop_clicked();
    void on_cmdFront_clicked();
    void on_cmdLeft_clicked();
    void on_cmdIsometric_clicked();
    void on_cmdFit_clicked();
    void on_cmdPerspective_toggled();
    void on_grpOverriding_toggled(bool checked);
    void on_grpSpindle_toggled(bool checked);
    void on_grpJog_toggled(bool checked);
    void on_grpHeightMap_toggled(bool arg1);
    void on_chkKeyboardControl_toggled(bool checked);
    void on_chkHeightMapBorderShow_toggled(bool checked);
    void on_chkHeightMapOriginShow_toggled(bool checked);
    void on_chkHeightMapInterpolationShow_toggled(bool checked);
    void on_chkHeightMapUse_clicked(bool checked);
    void on_chkHeightMapGridShow_toggled(bool checked);
    void on_txtHeightMapBorderX_valueChanged(double arg1);
    void on_txtHeightMapBorderWidth_valueChanged(double arg1);
    void on_txtHeightMapBorderY_valueChanged(double arg1);
    void on_txtHeightMapBorderHeight_valueChanged(double arg1);
    void on_txtHeightMapOriginX_valueChanged(double arg1);
    void on_txtHeightMapOriginY_valueChanged(double arg1);
    void on_txtHeightMapGridX_valueChanged(double arg1);
    void on_txtHeightMapGridY_valueChanged(double arg1);
    void on_txtHeightMapGridZBottom_valueChanged(double arg1);
    void on_txtHeightMapGridZTop_valueChanged(double arg1);
    void on_txtHeightMapProbeFeed_valueChanged(double arg1);
    void on_txtHeightMapInterpolationStepX_valueChanged(double arg1);
    void on_txtHeightMapInterpolationStepY_valueChanged(double arg1);
    void on_cmdHeightMapMode_toggled(bool checked);
    void on_cmdHeightMapCreate_clicked();
    void on_cmdHeightMapLoad_clicked();
    void on_cmdHeightMapOrigin_clicked();
    void on_cmdHeightMapBorderAuto_clicked();
    void on_cmdHeightMapOriginTool_clicked();
    void on_cmdYPlus_pressed();
    void on_cmdYPlus_released();
    void on_cmdYMinus_pressed();
    void on_cmdYMinus_released();
    void on_cmdXPlus_pressed();
    void on_cmdXPlus_released();
    void on_cmdXMinus_pressed();
    void on_cmdXMinus_released();
    void on_cmdZPlus_pressed();
    void on_cmdZPlus_released();
    void on_cmdZMinus_pressed();
    void on_cmdZMinus_released();
    void on_cmdAMinus_pressed();
    void on_cmdAMinus_released();
    void on_cmdAPlusX_pressed();
    void on_cmdAPlusX_released();
    void on_cmdAPlusY_pressed();
    void on_cmdAPlusY_released();
    void on_cmdStop_clicked();
    void onUserMotorDisableClicked();
    void onUserCoordinateSystemClicked();
    void onUserSetWorkZeroClicked();
    void onUserCommandClicked();
    void onUserCommandsConfigureClicked();
    void on_tblProgram_customContextMenuRequested(const QPoint &pos);
    void on_mnuViewWindows_aboutToShow();
    void on_mnuViewPanels_aboutToShow();
    void on_dockVisualizer_visibilityChanged(bool visible);
    void on_sliProgram_valueChanged(int value);

    void onConnectionDataReceived(QString data);
    void onConnectionErrorOccurred(QString error);
    void onConnectionConnected();
    void onConnectionDisconnected();
    void onTimerConnection();
    void onTimerStateQuery();
    void onTableInsertLine();
    void onTableDeleteLines();
    void onTableCutLines();
    void onTableCopyLines();
    void onTablePasteLines();
    void onTableUndo();
    void onTableRedo();
    void onTableCellChanged(int row, QString oldValue, QString newValue);
    void onTableCurrentChanged(const QModelIndex &idx1, const QModelIndex &idx2);
    void onTableSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected);
    void onOverridingToggled(bool checked);
    void onOverrideChanged();
    void onActRecentFileTriggered();
    void onSlbSpindleValueUserChanged();
    void onSlbSpindleValueChanged();
    void onCboCommandReturnPressed();
    void onDockTopLevelChanged(bool topLevel);
    void onScrollBarAction(int action);
#ifdef CANDLE_ENABLE_LEGACY_SCRIPTS
    void onScriptException(const QScriptValue &exception);
#endif
    void onActServiceProfilesSelected(bool checked);
#ifdef CANDLE_ENABLE_LEGACY_SCRIPTS
    void onBeforeScriptStart(QScriptEngine &engine);
#endif
    void onTableHistoryChanged(QStringList history, int currentIndex);

    void updateHeightMapInterpolationDrawer(bool reset = false);
    void placeVisualizerButtons();
    void initializeMarlinConnection();
    void processMarlinPosition(const QString &data);
    void updateControllerMode(const QString &codes, bool snapshot);

protected:
    void showEvent(QShowEvent *se);
    void hideEvent(QHideEvent *he);
    void resizeEvent(QResizeEvent *re);
    void timerEvent(QTimerEvent *);
    void closeEvent(QCloseEvent *ce);
    void dragEnterEvent(QDragEnterEvent *dee);
    void dropEvent(QDropEvent *de);
    QMenu *createPopupMenu() override;

private:
    static const int BUFFERLENGTH = 127;
    static const int PROGRESSMINLINES = 10000;
    static const int PROGRESSSTEP = 1000;    
    static const int RECENTFILESCOUNT = 10;

    enum SenderState {
        SenderUnknown = -1,
        SenderTransferring = 0,
        SenderPausing = 1,
        SenderPaused = 2,
        SenderStopping = 3,
        SenderStopped = 4,
        SenderChangingTool = 5
    };

    enum DeviceState {
        DeviceUnknown = -1,
        DeviceIdle = 1,
        DeviceAlarm = 2,
        DeviceRun = 3,
        DeviceHome = 4,
        DeviceHold0 = 5,
        DeviceHold1 = 6,
        DeviceQueue = 7,
        DeviceCheck = 8,
        DeviceDoor0 = 9,
        DeviceDoor1 = 10,
        DeviceDoor2 = 11,
        DeviceDoor3 = 12,
        DeviceJog = 13,
        DeviceSleep =14
    };

    enum SendCommandResult {
        SendDone = 0,
        SendEmpty = 1,
        SendQueue = 2
    };

    // Ui
    Ui::frmMain *ui;

    QMap<DeviceState, QString> m_deviceStatuses;
    QMap<DeviceState, QString> m_statusCaptions;
    QMap<DeviceState, QString> m_statusBackColors;
    QMap<DeviceState, QString> m_statusForeColors;
    QMap<QString, QString> m_defaultColors;

    QActionGroup *m_profilesActionGroup = nullptr;
    QComboBox *m_deviceProfile = nullptr;
    QString m_currentProfileName;

    QMenu *m_tableMenu;
    QMessageBox* m_senderErrorBox;
    QLabel *m_connectionBanner;
    QLabel *m_connectionIndicator;
    QToolButton *m_connectionRefreshButton;
    QList<QPushButton *> m_motorDisableButtons;
    QList<QPushButton *> m_coordinateButtons;
    int m_grblWorkCoordinate = 54;
    QDockWidget *m_cameraDock = nullptr;
    CameraWidget *m_cameraWidget = nullptr;
    QComboBox *m_cameraSettingsDevice = nullptr;
    QCheckBox *m_cameraSettingsMirror = nullptr;
    QGroupBox *m_userCommandsGroup;
    QGridLayout *m_userCommandsLayout;
    QPushButton *m_userCommandsConfigureButton;
    QList<QToolButton *> m_userCommandButtons;
    QVariantList m_userCommands;
#if defined(Q_OS_WIN) && QT_VERSION_MAJOR < 6
    QWinTaskbarButton *m_taskBarButton;
    QWinTaskbarProgress *m_taskBarProgress;
#endif

    // Parsers
    GcodeViewParse m_viewParser;
    GcodeViewParse m_probeParser;

    // State
    SenderState m_senderState;
    DeviceState m_deviceState;
    bool m_sdRun;

    // Visualizer drawers
    // TODO: Add machine table visualizer
    OriginDrawer *m_originDrawer;
    GcodeDrawer *m_codeDrawer;    
    GcodeDrawer *m_probeDrawer;
    GcodeDrawer *m_currentDrawer;
    ToolDrawer *m_toolDrawer;
    HeightMapBorderDrawer *m_heightMapBorderDrawer;
    OriginDrawer *m_heightMapOriginDrawer;
    HeightMapGridDrawer *m_heightMapGridDrawer;
    HeightMapInterpolationDrawer *m_heightMapInterpolationDrawer;
    SelectionDrawer *m_selectionDrawer;
    MachineBoundsDrawer *m_machineBoundsDrawer;

    // Table models
    GCodeTableModel m_programModel;
    GCodeTableModel m_probeModel;
    GCodeTableModel m_programHeightmapModel;
    GCodeTableModel *m_currentModel;
    HeightMapTableModel m_heightMapModel;

    // Table history managers
    TableHistoryManager *m_programTableHistoryManager;
    TableHistoryManager *m_programHeightmapTableHistoryManager;

    // Connections
    Connection *m_currentConnection;
    quint64 m_connectionGeneration = 0;
    QTcpServer *m_automationServer;
    AutomationServer *m_mcpServer = nullptr;
    int m_automationPort;
    QString m_automationInstanceId;
    QDateTime m_automationStartedAt;
    QDateTime m_automationArmedUntil;
    QStringList m_automationResponses;
    QString m_automationLastError;
    bool m_skipConnectionReset = false;
    bool m_grblDuplicateOk = false;
    bool m_expectDuplicateOk = false;

    // Queues
    QList<CommandAttributes> m_commands;
    QList<CommandQueue> m_queue;    

    // Forms
    frmSettings *m_settings;
    frmAbout *m_about;
    frmHelp *m_help;

    // Filenames
    QString m_settingsFileName;
    QString m_programFileName;
    QString m_heightMapFileName;
    QString m_lastFolder;
    QStringList m_recentFiles;
    QStringList m_recentHeightmaps;

    // Timers
    QTimer m_timerConnection;
    QTimer m_timerStateQuery;
    QBasicTimer m_timerToolAnimation;
    QElapsedTimer m_startTime;

    // Stored parser params
    QString m_storedParserStatus;

    // Flags
    bool m_programLoading;
    bool m_settingsLoading;
    bool m_fileChanged;
    bool m_heightMapChanged;

    bool m_homing;
    bool m_updateSpindleSpeed;
    bool m_updateParserStatus;

    bool m_reseting;
    bool m_resetCompleted;
    bool m_aborting;
    bool m_statusReceived;
    bool m_marlinProtocol;
    QString m_controllerUnits;
    QString m_controllerDistanceMode;
    QString m_controllerWorkSystem;

    bool m_heightMapMode;

    // Indices
    int m_fileCommandIndex;
    int m_fileProcessedCommandIndex;
    int m_probeIndex;
    int m_sdProcessedCommandIndex;

    // Current values
    int m_lastDrawnLineIndex;

    // Keyboard
    bool m_absoluteCoordinates;
    bool m_storedKeyboardControl;

    // Spindle
    bool m_spindleCW;

    // Jog
    QVector4D m_jogVector;

    // Script
#ifdef CANDLE_ENABLE_LEGACY_SCRIPTS
    QScriptEngine m_scriptEngine;
#endif
    ScriptApp* m_scriptApp;

    // TODO: remove
    ScriptVars m_storedVars;

    // Drag & drop
    QPoint m_mousePressPos;
    
    // In memory settings for plugins
    Storage m_storage;

    // Theme
    QPalette m_defaultPalette;
    QString m_defaultStyleName;

    // Futures
    QFuture<void> m_updateParserFuture;
    QFuture<void> m_updateProgramEstimatedTimeFuture;

    // Initialization
    void initVariables();
    void initUi();
    void initDrawers();
    void initProgramTable();
    void initScriptWrapper();
#ifdef CANDLE_ENABLE_LEGACY_SCRIPTS
    void initScriptEngine();
#endif

    // User commands replace the legacy QtScript usercommands plugin. They
    // are configured as data, never as executable scripts.
    QVariantList defaultUserCommands() const;
    void loadUserCommands();
    void saveUserCommands() const;
    void rebuildUserCommands();
    QIcon userCommandIcon(const QString &iconName) const;

    // Settings
    void preloadSettings();
    void loadSettings();
    void saveSettings();
    void applySettings();
    void applyTheme();
    void storeSettings();
    void restoreSettings();

    void updateDeviceProfiles();
    void updateDeviceProfileAvailability();
    void saveProfiles(QSettings &settings);
    void loadProfiles(QSettings &settings);

    // Plugins
    void loadPlugins();

    // Communication
    void grblReset();
    void startAutomationServer();
    void applyMcpSettings();
    void handleAutomationSocket(QTcpSocket *socket);
    void writeAutomationResponse(QTcpSocket *socket, int statusCode, const QJsonObject &response);
    QJsonObject handleAutomationRequest(const QString &method, const QString &path, const QJsonObject &request);
    QJsonObject automationStatus() const;
    QJsonObject automationError(const QString &message) const;
    bool automationArmed() const;
    bool automationRequiresArm(QJsonObject &response) const;
    bool automationReadOnlyCommand(const QString &command) const;
    SendCommandResult sendCommand(QString command, int tableIndex = -1, bool showInConsole = true, bool wait = false);
    void sendCommands(QString commands, int tableIndex = -1);
    bool programFitsBuffer(int firstRow);
    void sendNextFileCommands();
    QString evaluateCommand(QString command);

    // Parser
    void updateParser();
    void updateParserInBackground();
    void ensureParserUpdateNotRunning();
    void storeParserState();
    void restoreParserState();
    void restoreOffsets();
    void storeOffsetsVars(QString response);

    // Files/models
    QString loadAutomationFile(const QString &fileName);
    void loadFile(QString fileName);
    void loadFile(const QList<QString> &data);
    // Line-addressed view of the program text: either spans into a
    // memory-mapped file (offsets/lengths) or an already decoded list.
    struct LoadSource {
        QSharedPointer<ProgramSource> map;  // when set, lines are file spans
        QVector<int> offsets;
        QVector<int> lengths;
        QList<QString> list;                // used when 'map' is null
    };

    GcodeParser *beginProgramLoad(QProgressDialog &progress, QByteArray &headerState,
        int lineCount, const QSharedPointer<ProgramSource> &source);
    void finishProgramLoad(const QByteArray &headerState);
    void loadFileLines(QSharedPointer<LoadSource> lines, int lineCount);
    void loadFileLinesStream(std::function<bool(QString &, int &, int &)> nextLine, int lineCount);
    void reanchorProgramSource(const QString &fileName);
    bool saveChanges(bool heightMapMode);
    bool saveProgramToFile(QString fileName, GCodeTableModel *model);
    void loadHeightMap(QString fileName);
    bool saveHeightMap(QString fileName);
    void clearTable();
    void resetHeightmap();
    void newFile();
    void newHeightmap();

    // Ui
    void setupCoordsTextboxes();
    void updateControlsState();
    void updateLayouts();
    void updateRecentFilesMenu();
    void updateOverride(SliderBox *slider, int value, char command);
    void updateJogTitle();
    void addRecentFile(QString fileName);
    void addRecentHeightmap(QString fileName);
    QRectF borderRectFromTextboxes();
    QRectF borderRectFromExtremes();
    void updateHeightMapBorderDrawer();
    bool updateHeightMapGrid();
    void updateHeightMapGrid(double arg1);
    void resizeTableHeightMapSections();
    void scrollToTableIndex(QModelIndex index);
    bool eventFilter(QObject *obj, QEvent *event);
    void updateSliderProgramMaxValue();
    void updateConnectionBanner();
    void createNativeCameraDock();
    void createNativeCameraSettings();
    void resetTableSelection();
    void adjustButtonIconColors();

    // Utility
    int bufferLength();
    bool dataIsFloating(QString data);
    bool dataIsEnd(QString data);
    bool dataIsReset(QString data);
    void updateProgramEstimatedTime(const QVector<LineSegment> &lines);
    void ensureProgramEstimatedTimeUpdateNotRunning();
    QVector<LineSegment> subdivideSegment(LineSegment &segment);
    void jogStep();
    void jogContinuous();
    double toMetric(double value);
    double toInches(double value);
    bool compareCoordinates(double x, double y, double z);
    bool isGCodeFile(QString fileName);
    bool isHeightmapFile(QString fileName);
    int buttonSize();
    void setSenderState(SenderState state);
    void setDeviceState(DeviceState state);
    void completeTransfer();
    QString getLineInitCommands(int row);
    void processSettingsResponse(QString response);

    static bool actionLessThan(const QAction *a1, const QAction *a2);
    static bool actionTextLessThan(const QAction *a1, const QAction *a2);
#ifdef CANDLE_ENABLE_LEGACY_SCRIPTS
    static QScriptValue importExtension(QScriptContext *context, QScriptEngine *engine);
#endif
};

typedef QMap<QString, QList<QKeySequence>> ShortcutsMap;

#endif // FRMMAIN_H
