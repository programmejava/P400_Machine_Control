#include "PlatformPinMapper.h"

PinMapper makePinMapper(const std::string& platform)
{
    // ── 树莓派 5（gpiochip4, BCM 编号直接作为 offset）──────
    if (platform == "rpi5") {
        return [](int pin) -> std::pair<int,int> {
            return {4, pin};
        };
    }

    // ── 树莓派 4 / 3 / Zero（gpiochip0, BCM 编号直接作为 offset）─
    if (platform == "rpi4" || platform == "rpi3" || platform == "rpi") {
        return [](int pin) -> std::pair<int,int> {
            return {0, pin};
        };
    }

    // ── RK3588 / RK3568 / RK3399 等 Rockchip SBC ───────────
    // NanoPC-T6, 香橙派5/5Plus, Firefly RK3588 等均适用
    //
    // 引脚编号规则：bank * 1000 + offset
    //   offset = group_index * 8 + bit
    //   group: A=0, B=1, C=2, D=3
    //
    // 换算示例：
    //   GPIO0_A7  → bank=0, group=A(0), bit=7  → offset=7   → 0007
    //   GPIO1_C2  → bank=1, group=C(2), bit=2  → offset=18  → 1018
    //   GPIO3_B5  → bank=3, group=B(1), bit=5  → offset=13  → 3013
    //   GPIO4_D3  → bank=4, group=D(3), bit=3  → offset=27  → 4027
    //
    // libgpiod 中每个 bank 对应一个 /dev/gpiochipN
    if (platform == "rk3588" || platform == "rk3568" || platform == "rk3399") {
        return [](int pin) -> std::pair<int,int> {
            return {pin / 1000, pin % 1000};
        };
    }

    // ── AllWinner H616 / H618（香橙派 Zero3, Zero2W 等）────
    // 引脚编号 = port * 32 + pin_in_port
    // 例如 PC7 → port=C(2), pin=7 → 2*32+7=71
    // 所有 GPIO 归属同一 gpiochip0
    if (platform == "h616" || platform == "h618" || platform == "sunxi") {
        return [](int pin) -> std::pair<int,int> {
            return {0, pin};
        };
    }

    // ── Amlogic S905（香蕉派 M5, 香橙派 4 等）───────────────
    // gpiochip0 为主 GPIO 控制器，引脚号为内核 GPIO 号
    if (platform == "s905" || platform == "amlogic") {
        return [](int pin) -> std::pair<int,int> {
            return {0, pin};
        };
    }

    // ── 通用 SBC（gpiod generic）────────────────────────────
    // 引脚号格式与 rk3588 相同：chip*1000+offset
    // 适合任意多 gpiochip 的平台
    // platform == "generic" 或未知平台均走此分支
    return [](int pin) -> std::pair<int,int> {
        return {pin / 1000, pin % 1000};
    };
}
