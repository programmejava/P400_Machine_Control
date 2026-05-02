#pragma once
#include "IGpioHal.h"
#include "PlatformPinMapper.h"

#include <unordered_map>
#include <string>

// 前向声明 libgpiod v2 结构体
struct gpiod_chip;
struct gpiod_line_request;

/**
 * @brief 基于 libgpiod v2 的通用 GPIO HAL 实现
 *
 * libgpiod v2（2.0+）API 与 v1 完全不兼容，本实现针对 v2 编写。
 * 适用于任何支持 Linux 字符设备 GPIO 的 SBC。
 *
 * 每个逻辑引脚通过 configOutput/configInput 时独立申请一个
 * gpiod_line_request，由 m_requests 缓存复用。
 */
class GpiodHal final : public IGpioHal
{
public:
    explicit GpiodHal(PinMapper mapper, std::string platformName = "generic");
    ~GpiodHal() override;

    bool init()    override;
    void cleanup() override;

    void configOutput(int pin) override;
    void configInput(int pin)  override;
    void setOutput(int pin, bool high) override;
    bool readInput(int pin)    override;

    std::string backendName() const override;

private:
    /** 按需打开 gpiochip，已打开则复用 */
    struct gpiod_chip* getOrOpenChip(int chipNum);

    /** 内部申请单引脚 line_request 的公共实现 */
    void requestLine(int pin, bool isOutput);

    PinMapper   m_mapper;
    std::string m_platformName;

    // key = chip 编号
    std::unordered_map<int, struct gpiod_chip*>         m_chips;
    // key = 逻辑引脚号（config 中的值）
    std::unordered_map<int, struct gpiod_line_request*> m_requests;
};

