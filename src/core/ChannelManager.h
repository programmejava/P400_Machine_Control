#pragma once
#include <QObject>
#include <QString>
#include <QVector>
#include <memory>

#include "MachineConfig.h"
#include "BurnerController.h"
#include "hal/IGpioHal.h"

class SerialComm;
class DatabaseManager;

/**
 * @brief 多通道协调管理器
 *
 * 负责：
 *  1. 根据 MachineConfig 创建并初始化各通道的 BurnerController
 *  2. 提供"一键全部烧录"和"单通道烧录"接口
 *  3. 聚合各通道的状态信号转发给 UI 层
 *  4. 串口模式下管理响应路由
 *  5. 触发数据库记录写入
 */
class ChannelManager : public QObject
{
    Q_OBJECT
public:
    explicit ChannelManager(QObject* parent = nullptr);
    ~ChannelManager() override;

    /**
     * @brief 初始化：加载配置、创建GPIO HAL、创建各通道控制器
     * @param configPath  配置文件路径
     * @return true=成功
     */
    bool init(const QString& configPath);

    /**
     * @brief 用新配置重新初始化
     */
    bool reinit(const MachineConfig& config);

    /**
     * @brief 关闭所有资源
     */
    void shutdown();

    int  channelCount()  const { return m_controllers.size(); }
    bool isInitialized() const { return m_initialized; }

    const MachineConfig& config() const { return m_config; }
    MachineConfig&       configMut()    { return m_config; }

    BurnerController* controller(int idx) const;
    BurnerController* controllerById(const QString& id) const;

    QString gpioBackendName() const;

public slots:
    /**
     * @brief 触发所有已启用通道烧录
     * @param customData  自定义数据（可选，仅串口模式有效）
     */
    void burnAll(const QString& customData = QString());

    /**
     * @brief 触发指定通道烧录
     */
    void burnChannel(const QString& channelId, const QString& customData = QString());

    /**
     * @brief 复位所有通道到 Idle
     */
    void resetAll();

signals:
    void channelStateChanged(const QString& channelId, BurnerController::State state);
    void burnFinished(const QString& channelId, bool success,
                      const QString& customData, const QDateTime& time);
    void logMessage(const QString& channelId, const QString& msg);
    void errorOccurred(const QString& channelId, const QString& detail);
    void initCompleted(bool success, const QString& detail);

private slots:
    void onSerialDataReceived(const QByteArray& data);

private:
    void connectController(BurnerController* ctrl);
    int  nextCustomSeq();

    MachineConfig                          m_config;
    std::unique_ptr<IGpioHal>              m_gpioHal;
    std::unique_ptr<SerialComm>            m_serialComm;
    std::unique_ptr<DatabaseManager>       m_db;
    QVector<BurnerController*>             m_controllers;
    bool                                   m_initialized{false};
    int                                    m_customSeq{1};

    QByteArray                             m_serialBuffer;  // 串口粘包缓冲
};
