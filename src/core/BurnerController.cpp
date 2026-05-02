#include "BurnerController.h"
#include "P400SerialProtocol.h"
#include "communication/SerialComm.h"

#include <QThread>
#include <QtConcurrent/QtConcurrent>

BurnerController::BurnerController(const ChannelConfig& ch,
                                   std::shared_ptr<P400GpioSignal> signal,
                                   SerialComm* serialComm,
                                   const MachineConfig& config,
                                   QObject* parent)
    : QObject(parent)
    , m_ch(ch)
    , m_signal(std::move(signal))
    , m_serialComm(serialComm)
    , m_config(config)
{
    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(kPollIntervalMs);
    connect(m_pollTimer, &QTimer::timeout, this, &BurnerController::onPollTimer);
}

// ── 公共接口 ─────────────────────────────────────────────────
void BurnerController::startBurn(const QString& customData)
{
    if (m_state != State::Idle) {
        emit logMessage(channelId(), "通道忙，忽略本次触发");
        return;
    }

    m_lastCustomData = customData;
    m_lastBurnTime   = QDateTime::currentDateTime();
    emit logMessage(channelId(),
        QString("开始烧录%1").arg(
            customData.isEmpty() ? "" : "，自定义数据: " + customData));

    if (m_config.serialMode.enabled) {
        handleSerialBurn(customData);
    } else {
        handleGpioBurn(customData);
    }
}

void BurnerController::reset()
{
    m_pollTimer->stop();
    setState(State::Idle);
    emit logMessage(channelId(), "已复位");
}

// ── GPIO 模式触发 ─────────────────────────────────────────────
void BurnerController::handleGpioBurn(const QString& /*customData*/)
{
    setState(State::Triggering);
    m_pollTimeoutMs = kTriggerTimeoutMs;

    // 在后台线程中执行 CTRL 拉低/拉高（阻塞 ~200ms），完成后通知状态机
    QtConcurrent::run([this]() {
        m_signal->triggerBurn();
        // 触发完成后回到主线程继续轮询
        QMetaObject::invokeMethod(this, [this]() {
            m_pollTimeoutMs = kBurnTimeoutMs;
            setState(State::Burning);
            m_pollTimer->start();
        }, Qt::QueuedConnection);
    });
}

// ── 串口模式触发 ──────────────────────────────────────────────
void BurnerController::handleSerialBurn(const QString& customData)
{
    if (!m_serialComm || !m_serialComm->isOpen()) {
        emit errorOccurred(channelId(), "串口未打开");
        return;
    }

    // 发送 `P 命令
    QByteArray cmd = P400SerialProtocol::buildBurnCommand(customData);
    m_serialComm->sendData(cmd);
    emit logMessage(channelId(), QString("串口命令已发送: %1")
        .arg(QString::fromUtf8(cmd).trimmed()));

    setState(State::Triggering);
    m_pollTimeoutMs = kTriggerTimeoutMs + kSerialQueryDelay;

    // 串口模式下，稍等后开始轮询查询结果
    QTimer::singleShot(kSerialQueryDelay, this, [this]() {
        m_pollTimeoutMs = kBurnTimeoutMs;
        setState(State::Burning);
        m_pollTimer->start();
    });
}

// ── 轮询定时器回调 ────────────────────────────────────────────
void BurnerController::onPollTimer()
{
    m_pollTimeoutMs -= kPollIntervalMs;

    if (m_state == State::Burning) {
        if (m_config.serialMode.enabled) {
            // 串口模式：发送查询命令
            if (!m_serialComm || !m_serialComm->isOpen()) return;

            char chId = m_ch.id.empty() ? 'A' : m_ch.id[0];
            QByteArray query = P400SerialProtocol::buildQueryCommand(chId, "0");
            m_serialComm->sendData(query);

            // 等待响应（通过 SerialComm 的 dataReceived 信号处理）
            // 此处通过连接信号，见 ChannelManager 中的连接
        } else {
            // GPIO 模式：读取 STAT 引脚
            auto burnState = m_signal->readState();
            if (burnState == P400GpioSignal::BurnState::Busy) {
                // 仍在烧录中，继续等待
            } else if (burnState == P400GpioSignal::BurnState::Pass) {
                m_pollTimer->stop();
                setState(State::Pass);
                m_passCount++;
                emit burnFinished(channelId(), true, m_lastCustomData, m_lastBurnTime);
                emit logMessage(channelId(), "烧录成功 ✓");
                // 延迟复位到Idle
                QTimer::singleShot(1500, this, [this]() { setState(State::Idle); });
                return;
            } else if (burnState == P400GpioSignal::BurnState::Fail) {
                m_pollTimer->stop();
                setState(State::Fail);
                m_failCount++;
                emit burnFinished(channelId(), false, m_lastCustomData, m_lastBurnTime);
                emit logMessage(channelId(), "烧录失败 ✗");
                QTimer::singleShot(1500, this, [this]() { setState(State::Idle); });
                return;
            }
        }

        // 超时检查
        if (m_pollTimeoutMs <= 0) {
            m_pollTimer->stop();
            setState(State::Error);
            emit errorOccurred(channelId(), "烧录超时");
            emit logMessage(channelId(), "错误: 烧录超时");
            m_failCount++;
            emit burnFinished(channelId(), false, m_lastCustomData, m_lastBurnTime);
            QTimer::singleShot(2000, this, [this]() { setState(State::Idle); });
        }
    }
}

/**
 * @brief 处理串口模式下的查询响应（由 ChannelManager 调用）
 */
void BurnerController::setState(State s)
{
    if (m_state == s) return;
    m_state = s;
    emit stateChanged(channelId(), s);
}

QString BurnerController::stateString() const
{
    switch (m_state) {
    case State::Idle:        return "空闲";
    case State::Triggering:  return "触发中";
    case State::Burning:     return "烧录中";
    case State::ResultCheck: return "检查结果";
    case State::Pass:        return "成功";
    case State::Fail:        return "失败";
    case State::Error:       return "错误";
    }
    return "未知";
}
