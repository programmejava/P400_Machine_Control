#pragma once
#include <functional>
#include <utility>
#include <string>

/**
 * @brief 逻辑引脚号 → (gpiochip编号, offset) 映射器
 *
 * 各平台配置规范：
 *
 *  平台名称      | gpio_platform值 | 引脚号格式             | 示例
 * --------------|-----------------|----------------------|---------------------------
 *  树莓派 5      | "rpi5"          | BCM编号               | 17, 27, 22, 23
 *  树莓派 4/3    | "rpi4"          | BCM编号               | 17, 27, 22, 23
 *  RK3588        | "rk3588"        | bank*1000 + offset    | GPIO3_B5 → 3013
 *  (NanoPC-T6,  |                 | offset = group*8 + bit| GPIO0_A7 →    7
 *   香橙派5等)   |                 | A=0,B=8,C=16,D=24     | GPIO1_C2 → 1018
 *  其他通用SBC   | "generic"       | 同 rk3588 格式        | chip*1000+offset
 *
 * 树莓派用户：config.json 中引脚号保持 BCM 编号，无需改动。
 * RK3588 用户：引脚号使用 bank*1000+offset 编码，例如 GPIO3_B5 写 3013。
 */
using PinMapper = std::function<std::pair<int,int>(int logicalPin)>;

/**
 * @brief 根据平台名称返回对应的引脚映射器
 *
 * @param platform  平台标识字符串，来自 machine_config.json 的 gpio_platform 字段
 * @return PinMapper  映射函数对象，输入逻辑引脚号，返回 {chip编号, offset}
 */
PinMapper makePinMapper(const std::string& platform);
