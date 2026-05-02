#pragma once
#include "MachineConfig.h"
#include "hal/IGpioHal.h"
#include <functional>

/**
 * @brief P400 GPIO信号操作封装
 *
 * 基于手册《机台信号》第6章，封装：
 *  - CTRL 引脚触发（拉低200ms再拉高）
 *  - STAT1/STAT2/STAT3 读取与状态解析
 *
 * 支持 GPIO模式1~4，通过 gpioSignalMode 配置。
 */
class P400GpioSignal
{
public:
    /**
     * @brief GPIO模式1 下的烧录状态
     * 其他模式引脚逻辑不同，但最终映射到相同的 BurnState
     */
    enum class BurnState {
        Idle,    ///< 空闲
        Busy,    ///< 烧录中
        Pass,    ///< 成功
        Fail,    ///< 失败
        Unknown  ///< 无法判断（引脚未配置）
    };

    /**
     * @param hal         GPIO HAL 引用（由外部持有所有权）
     * @param ch          通道配置（引脚编号）
     * @param signalMode  GPIO模式 1~4
     */
    explicit P400GpioSignal(IGpioHal& hal,
                            const ChannelConfig& ch,
                            int signalMode = 1);

    /**
     * @brief 初始化：配置引脚方向
     * @return true=成功
     */
    bool init();

    /**
     * @brief 触发一次烧录（拉低CTRL 200ms 再拉高）
     *
     * 此函数会阻塞约 200ms（通过 QThread::msleep），
     * 调用者应在工作线程中调用。
     */
    void triggerBurn();

    /**
     * @brief 读取并解析当前烧录状态
     */
    BurnState readState() const;

    /**
     * @brief 返回通道ID，如 "A"
     */
    const std::string& channelId() const { return m_ch.id; }

private:
    BurnState decodeMode1(bool s1, bool s2, bool s3) const;
    BurnState decodeMode2(bool s1, bool s2, bool s3) const;
    BurnState decodeMode3(bool s1, bool s2, bool s3) const;
    BurnState decodeMode4(bool s1, bool s2, bool s3) const;

    IGpioHal&     m_hal;
    ChannelConfig m_ch;
    int           m_signalMode;
};
