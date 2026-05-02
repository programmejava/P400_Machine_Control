#include "P400GpioSignal.h"
#include <thread>
#include <chrono>

P400GpioSignal::P400GpioSignal(IGpioHal& hal,
                               const ChannelConfig& ch,
                               int signalMode)
    : m_hal(hal), m_ch(ch), m_signalMode(signalMode)
{
}

bool P400GpioSignal::init()
{
    if (m_ch.gpio_ctrl < 0) return false;

    // CTRL 为输出，初始高电平（空闲状态）
    m_hal.configOutput(m_ch.gpio_ctrl);
    m_hal.setOutput(m_ch.gpio_ctrl, true);

    // STAT1/2/3 为输入（内部上拉）
    if (m_ch.gpio_stat1 >= 0) m_hal.configInput(m_ch.gpio_stat1);
    if (m_ch.gpio_stat2 >= 0) m_hal.configInput(m_ch.gpio_stat2);
    if (m_ch.gpio_stat3 >= 0) m_hal.configInput(m_ch.gpio_stat3);

    return true;
}

void P400GpioSignal::triggerBurn()
{
    // 拉低 CTRL 维持 200ms，再拉高 — 符合手册要求 (≥100ms)
    m_hal.setOutput(m_ch.gpio_ctrl, false);
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    m_hal.setOutput(m_ch.gpio_ctrl, true);
}

P400GpioSignal::BurnState P400GpioSignal::readState() const
{
    if (m_ch.gpio_stat1 < 0 ||
        m_ch.gpio_stat2 < 0 ||
        m_ch.gpio_stat3 < 0)
        return BurnState::Unknown;

    bool s1 = m_hal.readInput(m_ch.gpio_stat1);
    bool s2 = m_hal.readInput(m_ch.gpio_stat2);
    bool s3 = m_hal.readInput(m_ch.gpio_stat3);

    switch (m_signalMode) {
    case 1: return decodeMode1(s1, s2, s3);
    case 2: return decodeMode2(s1, s2, s3);
    case 3: return decodeMode3(s1, s2, s3);
    case 4: return decodeMode4(s1, s2, s3);
    default: return decodeMode1(s1, s2, s3);
    }
}

// ── GPIO 模式1 解码 ──────────────────────────────────────────
// 手册表3-1：
//   空闲: STAT1=0, STAT2=0, STAT3=1
//   忙碌: STAT1=0, STAT2=0, STAT3=0
//   成功: STAT1=1, STAT2=0, STAT3=1
//   失败: STAT1=0, STAT2=1, STAT3=1
P400GpioSignal::BurnState P400GpioSignal::decodeMode1(bool s1, bool s2, bool s3) const
{
    if (!s1 && !s2 &&  s3) return BurnState::Idle;
    if (!s1 && !s2 && !s3) return BurnState::Busy;
    if ( s1 && !s2 &&  s3) return BurnState::Pass;
    if (!s1 &&  s2 &&  s3) return BurnState::Fail;
    return BurnState::Unknown;
}

// ── GPIO 模式2 解码 ──────────────────────────────────────────
// 手册表3-2：
//   空闲: STAT1=1, STAT2=1, STAT3=0
//   忙碌: STAT1=1, STAT2=1, STAT3=1
//   成功: STAT1=0, STAT2=1, STAT3=0
//   失败: STAT1=1, STAT2=0, STAT3=0
P400GpioSignal::BurnState P400GpioSignal::decodeMode2(bool s1, bool s2, bool s3) const
{
    if ( s1 &&  s2 && !s3) return BurnState::Idle;
    if ( s1 &&  s2 &&  s3) return BurnState::Busy;
    if (!s1 &&  s2 && !s3) return BurnState::Pass;
    if ( s1 && !s2 && !s3) return BurnState::Fail;
    return BurnState::Unknown;
}

// ── GPIO 模式3 解码 ──────────────────────────────────────────
// 手册表3-3：
//   空闲: STAT1=0, STAT2=0, STAT3=0
//   忙碌: STAT1=0, STAT2=0, STAT3=1
//   成功: STAT1=1, STAT2=0, STAT3=0
//   失败: STAT1=0, STAT2=1, STAT3=0
P400GpioSignal::BurnState P400GpioSignal::decodeMode3(bool s1, bool s2, bool s3) const
{
    if (!s1 && !s2 && !s3) return BurnState::Idle;
    if (!s1 && !s2 &&  s3) return BurnState::Busy;
    if ( s1 && !s2 && !s3) return BurnState::Pass;
    if (!s1 &&  s2 && !s3) return BurnState::Fail;
    return BurnState::Unknown;
}

// ── GPIO 模式4 解码 ──────────────────────────────────────────
// 手册表3-4：
//   空闲: STAT1=0, STAT2=0, STAT3=0
//   忙碌: STAT1=0, STAT2=0, STAT3=1
//   成功: STAT1=1, STAT2=0, STAT3=0
//   失败: STAT1=0, STAT2=1, STAT3=0
P400GpioSignal::BurnState P400GpioSignal::decodeMode4(bool s1, bool s2, bool s3) const
{
    if (!s1 && !s2 && !s3) return BurnState::Idle;
    if (!s1 && !s2 &&  s3) return BurnState::Busy;
    if ( s1 && !s2 && !s3) return BurnState::Pass;
    if (!s1 &&  s2 && !s3) return BurnState::Fail;
    return BurnState::Unknown;
}
