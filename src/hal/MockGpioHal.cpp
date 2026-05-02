#include "MockGpioHal.h"

bool MockGpioHal::init()
{
    return true;
}

void MockGpioHal::cleanup()
{
    m_pinState.clear();
}

void MockGpioHal::configOutput(int pin)
{
    // 默认输出高电平（模拟CTRL初始状态）
    if (m_pinState.find(pin) == m_pinState.end())
        m_pinState[pin] = true;
}

void MockGpioHal::configInput(int pin)
{
    // 默认输入高电平（模拟上拉）
    if (m_pinState.find(pin) == m_pinState.end())
        m_pinState[pin] = true;
}

void MockGpioHal::setOutput(int pin, bool high)
{
    m_pinState[pin] = high;
}

bool MockGpioHal::readInput(int pin)
{
    auto it = m_pinState.find(pin);
    if (it != m_pinState.end())
        return it->second;
    return true;  // 默认高电平（上拉）
}

std::string MockGpioHal::backendName() const
{
    return "MockGpioHal (simulation)";
}

void MockGpioHal::simulateInput(int pin, bool high)
{
    m_pinState[pin] = high;
}

bool MockGpioHal::getOutput(int pin) const
{
    auto it = m_pinState.find(pin);
    if (it != m_pinState.end())
        return it->second;
    return true;
}
