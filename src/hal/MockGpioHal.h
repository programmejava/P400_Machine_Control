#pragma once
#include "IGpioHal.h"
#include <unordered_map>

/**
 * @brief Mock GPIO 实现 — 用于在没有真实硬件的 PC 上开发/测试
 *
 * 所有引脚状态保存在内存中，可通过 simulateInput() 注入测试数据。
 */
class MockGpioHal final : public IGpioHal
{
public:
    MockGpioHal() = default;
    ~MockGpioHal() override = default;

    bool init()    override;
    void cleanup() override;

    void configOutput(int pin) override;
    void configInput(int pin)  override;
    void setOutput(int pin, bool high) override;
    bool readInput(int pin)    override;

    std::string backendName() const override;

    /**
     * @brief 测试辅助：外部设置某个输入引脚的模拟值
     */
    void simulateInput(int pin, bool high);

    /**
     * @brief 测试辅助：读取某个输出引脚的当前值
     */
    bool getOutput(int pin) const;

private:
    std::unordered_map<int, bool> m_pinState;
};
