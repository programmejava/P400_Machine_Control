#pragma once
#include "IGpioHal.h"

/**
 * @brief 树莓派5 lgpio 实现
 *
 * 使用 lgpio 库（/dev/gpiochip4 for RPi5）。
 * 编译时需链接 -llgpio，由 CMake GPIO_BACKEND=lgpio 控制。
 */
class RpiGpioHal final : public IGpioHal
{
public:
    explicit RpiGpioHal(int chipNum = 4);  // RPi5默认 gpiochip4
    ~RpiGpioHal() override;

    bool init()    override;
    void cleanup() override;

    void configOutput(int pin) override;
    void configInput(int pin)  override;
    void setOutput(int pin, bool high) override;
    bool readInput(int pin)    override;

    std::string backendName() const override;

private:
    int  m_chipNum{4};
    int  m_handle{-1};   // lgpio chip handle
};
