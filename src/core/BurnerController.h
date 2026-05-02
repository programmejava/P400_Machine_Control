#pragma once
#include <QObject>
#include <QTimer>
#include <QString>
#include <QDateTime>
#include <memory>

#include "MachineConfig.h"
#include "P400GpioSignal.h"

class SerialComm;

/**
 * @brief 单通道烧录控制器（状态机）
 *
 * 状态转移：
 *   Idle
 *    └─[startBurn()]──▶ Triggering
 *                          └─[STAT3变低 / 超时]──▶ Burning
 *                                                     └─[STAT3变高]──▶ ResultCheck
 *                                                                         ├─ Pass
 *                                                                         └─ Fail
 *
 * 使用 QTimer 轮询 STAT 引脚，不阻塞主线程。
 * 触发（拉低CTRL）在单独线程中执行，触发完成后回到 Qt 事件循环。
 */
class BurnerController : public QObject
{
    Q_OBJECT
public:
    enum class State {
        Idle,
        Triggering,
        Burning,
        ResultCheck,
        Pass,
        Fail,
        Error
    };
    Q_ENUM(State)

    /**
     * @param ch          通道配置
     * @param signal      已初始化的GPIO信号对象（共享HAL）
     * @param serialComm  串口通信对象（串口模式时使用，可为nullptr）
     * @param config      全局机台配置引用
     * @param parent
     */
    explicit BurnerController(const ChannelConfig& ch,
                              std::shared_ptr<P400GpioSignal> signal,
                              SerialComm* serialComm,
                              const MachineConfig& config,
                              QObject* parent = nullptr);

    ~BurnerController() override = default;

    State       state()     const { return m_state; }
    QString     channelId() const { return QString::fromStdString(m_ch.id); }
    int         passCount() const { return m_passCount; }
    int         failCount() const { return m_failCount; }
    QString     lastCustomData() const { return m_lastCustomData; }
    QDateTime   lastBurnTime()  const { return m_lastBurnTime; }
    QString     stateString()   const;

public slots:
    /**
     * @brief 触发一次烧录
     * @param customData  自定义数据（仅串口模式+自定义数据功能开启时有效）
     */
    void startBurn(const QString& customData = QString());

    /**
     * @brief 强制复位到 Idle 状态（异常恢复用）
     */
    void reset();

signals:
    void stateChanged(const QString& channelId, BurnerController::State state);
    void burnFinished(const QString& channelId, bool success,
                      const QString& customData, const QDateTime& time);
    void logMessage(const QString& channelId, const QString& msg);
    void errorOccurred(const QString& channelId, const QString& detail);

private slots:
    void onPollTimer();

private:
    void setState(State s);
    void handleGpioBurn(const QString& customData);
    void handleSerialBurn(const QString& customData);

    ChannelConfig                   m_ch;
    std::shared_ptr<P400GpioSignal> m_signal;
    SerialComm*                     m_serialComm{nullptr};
    const MachineConfig&            m_config;

    State     m_state{State::Idle};
    QTimer*   m_pollTimer{nullptr};

    int       m_passCount{0};
    int       m_failCount{0};
    int       m_pollTimeoutMs{0};
    QString   m_lastCustomData;
    QDateTime m_lastBurnTime;

    static constexpr int kTriggerTimeoutMs  = 1000;   // 触发后等待STAT3变低的超时
    static constexpr int kBurnTimeoutMs     = 60000;  // 烧录最长等待时间 60s
    static constexpr int kPollIntervalMs    = 100;    // 轮询间隔 100ms
    static constexpr int kSerialQueryDelay  = 500;    // 串口查询延迟
};
