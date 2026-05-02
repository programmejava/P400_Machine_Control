#include "ChannelManager.h"
#include "P400GpioSignal.h"
#include "P400SerialProtocol.h"
#include "communication/SerialComm.h"
#include "database/DatabaseManager.h"

#include <QDebug>

ChannelManager::ChannelManager(QObject* parent)
    : QObject(parent)
{
}

ChannelManager::~ChannelManager()
{
    shutdown();
}

// ── 初始化 ────────────────────────────────────────────────────
bool ChannelManager::init(const QString& configPath)
{
    if (!m_config.loadFromFile(configPath.toStdString())) {
        emit initCompleted(false, "配置文件加载失败: " + configPath);
        return false;
    }
    return reinit(m_config);
}

bool ChannelManager::reinit(const MachineConfig& config)
{
    shutdown();
    m_config = config;

    // ── 初始化 GPIO HAL ──────────────────────────────────────
    m_gpioHal = createGpioHal(m_config.gpioPlatform, m_config.gpioBackend);
    if (!m_gpioHal->init()) {
        QString msg = QString("GPIO初始化失败 (%1)")
            .arg(QString::fromStdString(m_gpioHal->backendName()));
        emit initCompleted(false, msg);
        return false;
    }
    emit logMessage("SYS", QString("GPIO后端: %1")
        .arg(QString::fromStdString(m_gpioHal->backendName())));

    // ── 初始化数据库 ─────────────────────────────────────────
    m_db = std::make_unique<DatabaseManager>();
    m_db->init("burn_records.db");

    // ── 初始化串口（串口模式时）──────────────────────────────
    if (m_config.serialMode.enabled) {
        m_serialComm = std::make_unique<SerialComm>(this);
        if (!m_serialComm->open(
                QString::fromStdString(m_config.serialMode.port),
                m_config.serialMode.baud)) {
            emit logMessage("SYS", QString("警告: 串口 %1 打开失败，串口模式不可用")
                .arg(QString::fromStdString(m_config.serialMode.port)));
        } else {
            connect(m_serialComm.get(), &SerialComm::dataReceived,
                    this, &ChannelManager::onSerialDataReceived);
        }
    }

    // ── 创建各通道控制器 ─────────────────────────────────────
    m_customSeq = m_config.customData.startSeq;

    for (const auto& ch : m_config.channels) {
        if (!ch.enabled) continue;

        auto signal = std::make_shared<P400GpioSignal>(
            *m_gpioHal, ch, m_config.gpioSignalMode);

        if (!signal->init()) {
            emit logMessage("SYS", QString("通道 %1 GPIO初始化失败，已跳过")
                .arg(QString::fromStdString(ch.id)));
            continue;
        }

        auto* ctrl = new BurnerController(
            ch, signal, m_serialComm.get(), m_config, this);
        connectController(ctrl);
        m_controllers.append(ctrl);

        emit logMessage("SYS", QString("通道 %1 已就绪 (CTRL=GPIO%2)")
            .arg(QString::fromStdString(ch.id))
            .arg(ch.gpio_ctrl));
    }

    m_initialized = !m_controllers.isEmpty();
    emit initCompleted(m_initialized,
        m_initialized ? QString("已初始化 %1 个通道").arg(m_controllers.size())
                      : "没有可用的通道，请检查配置");
    return m_initialized;
}

// ── 关闭 ─────────────────────────────────────────────────────
void ChannelManager::shutdown()
{
    for (auto* ctrl : m_controllers)
        ctrl->deleteLater();
    m_controllers.clear();

    if (m_serialComm) {
        m_serialComm->close();
        m_serialComm.reset();
    }

    if (m_gpioHal) {
        m_gpioHal->cleanup();
        m_gpioHal.reset();
    }

    m_db.reset();
    m_initialized = false;
}

// ── 烧录控制 ─────────────────────────────────────────────────
void ChannelManager::burnAll(const QString& customData)
{
    for (auto* ctrl : m_controllers) {
        QString data = customData;
        if (m_config.customData.enabled && data.isEmpty()) {
            data = P400SerialProtocol::generateCustomData(
                QString::fromStdString(m_config.customData.format),
                nextCustomSeq());
        }
        ctrl->startBurn(data);
    }
}

void ChannelManager::burnChannel(const QString& channelId, const QString& customData)
{
    auto* ctrl = controllerById(channelId);
    if (!ctrl) return;

    QString data = customData;
    if (m_config.customData.enabled && data.isEmpty()) {
        data = P400SerialProtocol::generateCustomData(
            QString::fromStdString(m_config.customData.format),
            nextCustomSeq());
    }
    ctrl->startBurn(data);
}

void ChannelManager::resetAll()
{
    for (auto* ctrl : m_controllers)
        ctrl->reset();
}

// ── 通道访问 ─────────────────────────────────────────────────
BurnerController* ChannelManager::controller(int idx) const
{
    if (idx < 0 || idx >= m_controllers.size()) return nullptr;
    return m_controllers[idx];
}

BurnerController* ChannelManager::controllerById(const QString& id) const
{
    for (auto* ctrl : m_controllers)
        if (ctrl->channelId() == id) return ctrl;
    return nullptr;
}

QString ChannelManager::gpioBackendName() const
{
    if (m_gpioHal)
        return QString::fromStdString(m_gpioHal->backendName());
    return "未初始化";
}

// ── 串口响应路由 ──────────────────────────────────────────────
void ChannelManager::onSerialDataReceived(const QByteArray& data)
{
    m_serialBuffer.append(data);

    // 按行解析（`C 响应以行为单位）
    while (m_serialBuffer.contains('\n')) {
        int pos = m_serialBuffer.indexOf('\n');
        QByteArray line = m_serialBuffer.left(pos).trimmed();
        m_serialBuffer.remove(0, pos + 1);

        if (line.startsWith("`C")) {
            auto result = P400SerialProtocol::parseQueryResponse(line);
            if (!result.valid) continue;

            QString chId = QString(QChar(result.channelId));
            auto* ctrl = controllerById(chId);
            if (!ctrl) continue;

            // 将结果通知到控制器（通过信号，控制器在Burning状态时处理）
            if (ctrl->state() == BurnerController::State::Burning) {
                if (result.success) {
                    emit logMessage(chId, QString("串口响应: 烧录成功，数据=%1")
                        .arg(result.returnedData));
                    emit burnFinished(chId, true, result.returnedData,
                                      QDateTime::currentDateTime());
                } else {
                    emit logMessage(chId, QString("串口响应: 烧录失败，数据=%1")
                        .arg(result.returnedData));
                    emit burnFinished(chId, false, result.returnedData,
                                      QDateTime::currentDateTime());
                }
            }
        }
    }
}

// ── 信号连接 ─────────────────────────────────────────────────
void ChannelManager::connectController(BurnerController* ctrl)
{
    connect(ctrl, &BurnerController::stateChanged,
            this,  &ChannelManager::channelStateChanged);

    connect(ctrl, &BurnerController::burnFinished,
            this,  [this](const QString& chId, bool success,
                          const QString& customData, const QDateTime& time) {
        // 写入数据库
        if (m_db)
            m_db->insertRecord(chId, success, customData, time);
        emit burnFinished(chId, success, customData, time);
    });

    connect(ctrl, &BurnerController::logMessage,
            this,  &ChannelManager::logMessage);

    connect(ctrl, &BurnerController::errorOccurred,
            this,  &ChannelManager::errorOccurred);
}

int ChannelManager::nextCustomSeq()
{
    return m_customSeq++;
}
