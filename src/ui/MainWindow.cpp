#include "MainWindow.h"
#include "ChannelWidget.h"
#include "LogPanel.h"
#include "StatisticsDialog.h"
#include "SettingsDialog.h"
#include "database/DatabaseManager.h"

#include <QToolBar>
#include <QAction>
#include <QSplitter>
#include <QScrollArea>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QCloseEvent>
#include <QMessageBox>
#include <QFile>
#include <QApplication>
#include <QStandardPaths>
#include <QDir>
#include <QTimer>
#include <QStatusBar>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QString("P400 烧录机台控制  v%1").arg(APP_VERSION));
    setMinimumSize(900, 620);

    // 确定配置文件路径（优先本地目录）
    m_configPath = "config/machine_config.json";
    if (!QFile::exists(m_configPath)) {
        QString appData = QStandardPaths::writableLocation(
            QStandardPaths::AppDataLocation);
        QDir().mkpath(appData);
        m_configPath = appData + "/machine_config.json";
    }

    m_manager = new ChannelManager(this);

    buildUI();
    loadStyleSheet();
    connectManager();

    // 初始化（延迟100ms，让窗口先显示）
    QTimer::singleShot(100, this, [this]() {
        if (!m_manager->init(m_configPath)) {
            // init 失败时 ChannelManager 已 emit 了具体错误；
            // 若配置文件本身不存在才提示引导用户
            if (!QFile::exists(m_configPath))
                onLogMessage("SYS", "配置文件不存在，请在 设置 中配置通道后保存");
        }
    });
}

MainWindow::~MainWindow()
{
    m_manager->shutdown();
}

// ── 构建UI ────────────────────────────────────────────────────
void MainWindow::buildUI()
{
    buildToolBar();

    auto* centralWidget = new QWidget(this);
    auto* mainLayout    = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(6, 6, 6, 6);
    mainLayout->setSpacing(6);

    // 通道卡片区（横向排列，可滚动）
    auto* scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setObjectName("channelScrollArea");
    scrollArea->setFixedHeight(260);

    auto* channelContainer = new QWidget;
    channelContainer->setObjectName("channelContainer");
    m_channelWidgets.clear();  // 占位，由 connectManager 刷新

    scrollArea->setWidget(channelContainer);
    mainLayout->addWidget(scrollArea);

    // 日志面板（可拉伸）
    m_logPanel = new LogPanel(this);
    mainLayout->addWidget(m_logPanel, 1);

    setCentralWidget(centralWidget);
    buildStatusBar();
}

void MainWindow::buildToolBar()
{
    auto* tb = addToolBar("主工具栏");
    tb->setObjectName("mainToolBar");
    tb->setMovable(false);
    tb->setIconSize(QSize(20, 20));

    auto* actBurnAll = new QAction("▶ 全部烧录", this);
    actBurnAll->setToolTip("触发所有已启用通道同时烧录");
    actBurnAll->setObjectName("actBurnAll");

    auto* actReset = new QAction("↺ 全部复位", this);
    actReset->setToolTip("将所有通道复位到空闲状态");

    auto* actStats = new QAction("📊 统计", this);
    actStats->setToolTip("查看烧录统计报表");

    auto* actSettings = new QAction("⚙ 设置", this);
    actSettings->setToolTip("打开机台参数配置");

    tb->addAction(actBurnAll);
    tb->addSeparator();
    tb->addAction(actReset);
    tb->addSeparator();
    tb->addAction(actStats);
    tb->addAction(actSettings);

    connect(actBurnAll,  &QAction::triggered, this, &MainWindow::onBurnAll);
    connect(actReset,    &QAction::triggered, this, &MainWindow::onResetAll);
    connect(actStats,    &QAction::triggered, this, &MainWindow::onShowStats);
    connect(actSettings, &QAction::triggered, this, &MainWindow::onOpenSettings);
}

void MainWindow::buildStatusBar()
{
    m_lblStatus = new QLabel("初始化中...", this);
    m_lblGpioBackend = new QLabel("GPIO: -", this);
    m_lblTotalStats  = new QLabel("今日 通过:0  失败:0", this);

    statusBar()->addWidget(m_lblStatus, 1);
    statusBar()->addPermanentWidget(m_lblGpioBackend);
    statusBar()->addPermanentWidget(new QLabel("|", this));
    statusBar()->addPermanentWidget(m_lblTotalStats);
}

// ── 通道卡片刷新 ─────────────────────────────────────────────
void MainWindow::buildChannelArea()
{
    // 获取滚动区内容容器
    auto* scrollArea = findChild<QScrollArea*>("channelScrollArea");
    if (!scrollArea) return;

    // 清除旧卡片
    for (auto* w : m_channelWidgets)
        w->deleteLater();
    m_channelWidgets.clear();

    auto* container = new QWidget;
    container->setObjectName("channelContainer");
    auto* hLayout = new QHBoxLayout(container);
    hLayout->setContentsMargins(8, 8, 8, 8);
    hLayout->setSpacing(12);

    for (int i = 0; i < m_manager->channelCount(); ++i) {
        auto* ctrl = m_manager->controller(i);
        if (!ctrl) continue;

        auto* w = new ChannelWidget(ctrl->channelId(), this);
        w->setState(ctrl->state());
        w->setPassCount(ctrl->passCount(), ctrl->failCount());

        connect(w, &ChannelWidget::burnRequested,
                this, [this](const QString& chId) {
            m_manager->burnChannel(chId);
        });
        connect(w, &ChannelWidget::resetRequested,
                this, [this](const QString& chId) {
            if (auto* c = m_manager->controllerById(chId))
                c->reset();
        });

        hLayout->addWidget(w);
        m_channelWidgets.append(w);
    }

    hLayout->addStretch();
    scrollArea->setWidget(container);
}

// ── Manager 信号连接 ─────────────────────────────────────────
void MainWindow::connectManager()
{
    connect(m_manager, &ChannelManager::channelStateChanged,
            this, &MainWindow::onChannelStateChanged);
    connect(m_manager, &ChannelManager::burnFinished,
            this, &MainWindow::onBurnFinished);
    connect(m_manager, &ChannelManager::logMessage,
            this, &MainWindow::onLogMessage);
    connect(m_manager, &ChannelManager::errorOccurred,
            this, &MainWindow::onErrorOccurred);
    connect(m_manager, &ChannelManager::initCompleted,
            this, &MainWindow::onInitCompleted);
}

// ── Slots ─────────────────────────────────────────────────────
void MainWindow::onBurnAll()
{
    m_manager->burnAll();
}

void MainWindow::onResetAll()
{
    m_manager->resetAll();
}

void MainWindow::onOpenSettings()
{
    SettingsDialog dlg(m_manager->config(), this);
    connect(&dlg, &SettingsDialog::configSaved,
            this, [this](const MachineConfig& cfg) {
        cfg.saveToFile(m_configPath.toStdString());
        m_manager->reinit(cfg);
        buildChannelArea();
        onLogMessage("SYS", "配置已保存并重新初始化");
    });
    dlg.exec();
}

void MainWindow::onShowStats()
{
    // 通过 ChannelManager 访问数据库（临时创建一个只读实例）
    DatabaseManager db;
    db.init("burn_records.db");
    StatisticsDialog dlg(&db, this);
    dlg.exec();
}

void MainWindow::onChannelStateChanged(const QString& chId, BurnerController::State state)
{
    for (auto* w : m_channelWidgets) {
        if (w->channelId() == chId) {
            w->setState(state);
            break;
        }
    }
}

void MainWindow::onBurnFinished(const QString& chId, bool success,
                                const QString& customData, const QDateTime& /*time*/)
{
    if (success) m_totalPass++;
    else         m_totalFail++;

    // 更新通道卡片计数
    for (auto* w : m_channelWidgets) {
        if (w->channelId() == chId) {
            if (auto* ctrl = m_manager->controllerById(chId))
                w->setPassCount(ctrl->passCount(), ctrl->failCount());
            if (!customData.isEmpty())
                w->setCustomData(customData);
            break;
        }
    }
    updateStatusBar();
}

void MainWindow::onLogMessage(const QString& chId, const QString& msg)
{
    if (m_logPanel)
        m_logPanel->appendLog(chId, msg);
}

void MainWindow::onErrorOccurred(const QString& chId, const QString& detail)
{
    if (m_logPanel)
        m_logPanel->appendLog(chId, "<span style='color:#ff6666;'>错误: " +
                              detail.toHtmlEscaped() + "</span>");
}

void MainWindow::onInitCompleted(bool success, const QString& detail)
{
    m_lblStatus->setText(success ? "就绪" : "初始化失败");
    m_lblGpioBackend->setText("GPIO: " + m_manager->gpioBackendName());
    onLogMessage("SYS", detail);

    if (success)
        buildChannelArea();
}

void MainWindow::updateStatusBar()
{
    m_lblTotalStats->setText(
        QString("今日 通过:%1  失败:%2").arg(m_totalPass).arg(m_totalFail));
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    m_manager->shutdown();
    event->accept();
}

// ── 样式表加载 ────────────────────────────────────────────────
void MainWindow::loadStyleSheet()
{
    QFile f(":/styles/dark_industrial.qss");
    if (f.open(QFile::ReadOnly | QFile::Text)) {
        qApp->setStyleSheet(QString::fromUtf8(f.readAll()));
    }
}
