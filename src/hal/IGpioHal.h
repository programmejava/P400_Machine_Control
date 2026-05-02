#pragma once
#include <memory>
#include <string>

/**
 * @brief GPIO硬件抽象层接口
 *
 * 所有平台相关的GPIO操作都通过此接口进行，业务代码不直接依赖任何平台库。
 * 替换平台只需提供此接口的新实现，并修改 createGpioHal() 工厂函数。
 */
class IGpioHal
{
public:
    virtual ~IGpioHal() = default;

    /**
     * @brief 初始化GPIO子系统
     * @return true=成功, false=失败
     */
    virtual bool init() = 0;

    /**
     * @brief 释放GPIO资源
     */
    virtual void cleanup() = 0;

    /**
     * @brief 将引脚配置为输出模式
     * @param pin BCM编号（树莓派）或逻辑编号（其他平台）
     */
    virtual void configOutput(int pin) = 0;

    /**
     * @brief 将引脚配置为输入模式（内部上拉）
     * @param pin BCM编号
     */
    virtual void configInput(int pin) = 0;

    /**
     * @brief 设置输出引脚电平
     * @param pin BCM编号
     * @param high true=高电平, false=低电平
     */
    virtual void setOutput(int pin, bool high) = 0;

    /**
     * @brief 读取输入引脚电平
     * @param pin BCM编号
     * @return true=高电平, false=低电平
     */
    virtual bool readInput(int pin) = 0;

    /**
     * @brief 返回后端描述字符串（用于日志/调试）
     */
    virtual std::string backendName() const = 0;
};

/**
 * @brief 工厂函数 — 根据 platform / backend 字符串创建对应平台的 GPIO HAL
 *
 * @param platform  平台标识，来自 machine_config.json 的 gpio_platform 字段
 *                  可选值: "rpi5" | "rpi4" | "rk3588" | "h616" | "generic" | "mock"
 * @param backend   后端选择，来自 machine_config.json 的 gpio_backend 字段
 *                  可选值: "auto" | "lgpio" | "gpiod" | "mock"
 *                  "auto" = 运行时自动选最优后端（RPi 优先 lgpio，其他 SBC 用 gpiod）
 *        在 hal/GpioHalFactory.cpp 中定义
 */
std::unique_ptr<IGpioHal> createGpioHal(
    const std::string& platform = "rpi5",
    const std::string& backend  = "auto");
