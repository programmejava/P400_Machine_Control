#include "RpiGpioHal.h"

#ifdef HAS_LGPIO
#include <lgpio.h>
#endif

#include <stdexcept>
#include <string>

RpiGpioHal::RpiGpioHal(int chipNum)
    : m_chipNum(chipNum)
{
}

RpiGpioHal::~RpiGpioHal()
{
    cleanup();
}

bool RpiGpioHal::init()
{
#ifdef HAS_LGPIO
    m_handle = lgGpiochipOpen(m_chipNum);
    return (m_handle >= 0);
#else
    return false;
#endif
}

void RpiGpioHal::cleanup()
{
#ifdef HAS_LGPIO
    if (m_handle >= 0) {
        lgGpiochipClose(m_handle);
        m_handle = -1;
    }
#endif
}

void RpiGpioHal::configOutput(int pin)
{
#ifdef HAS_LGPIO
    lgGpioClaimOutput(m_handle, 0, pin, 1);  // 默认高电平（CTRL初始拉高）
#else
    (void)pin;
#endif
}

void RpiGpioHal::configInput(int pin)
{
#ifdef HAS_LGPIO
    lgGpioClaimInput(m_handle, LG_SET_PULL_UP, pin);
#else
    (void)pin;
#endif
}

void RpiGpioHal::setOutput(int pin, bool high)
{
#ifdef HAS_LGPIO
    lgGpioWrite(m_handle, pin, high ? 1 : 0);
#else
    (void)pin; (void)high;
#endif
}

bool RpiGpioHal::readInput(int pin)
{
#ifdef HAS_LGPIO
    int val = lgGpioRead(m_handle, pin);
    return (val == 1);
#else
    (void)pin;
    return true;
#endif
}

std::string RpiGpioHal::backendName() const
{
    return "lgpio (RPi5 gpiochip" + std::to_string(m_chipNum) + ")";
}
