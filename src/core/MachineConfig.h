#pragma once
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

/**
 * @brief 单通道GPIO引脚配置
 */
struct ChannelConfig
{
    std::string id;       // "A" / "B" / "C" / "D"
    bool   enabled{false};
    int    gpio_ctrl{-1};
    int    gpio_stat1{-1};
    int    gpio_stat2{-1};
    int    gpio_stat3{-1};
};

/**
 * @brief 串口机台模式配置
 */
struct SerialModeConfig
{
    bool        enabled{false};
    std::string port{"/dev/ttyUSB0"};
    int         baud{115200};
};

/**
 * @brief 自定义数据写入配置（可选功能）
 */
struct CustomDataConfig
{
    bool        enabled{false};
    std::string format{"SN{YYYYMMDD}{seq:06d}"};  // 支持日期/序号占位符
    int         startSeq{1};
};

/**
 * @brief MES上报配置
 */
struct MesConfig
{
    bool        enabled{false};
    std::string url{"http://mes-server/api/burn"};
    int         timeoutMs{3000};
};

/**
 * @brief 全局机台配置
 *
 * 从 JSON 文件加载，支持运行时保存。
 * gpio_signal_mode: 1~4，对应手册中的GPIO模式1~4
 */
struct MachineConfig
{
    int                       gpioSignalMode{1};
    std::string               gpioPlatform{"rpi5"};  // 平台标识，驱动引脚映射器
    // gpio_backend: "auto" | "lgpio" | "gpiod" | "mock"
    // auto = 运行时根据平台自动选最优后端
    std::string               gpioBackend{"auto"};
    std::vector<ChannelConfig> channels;
    SerialModeConfig           serialMode;
    CustomDataConfig           customData;
    MesConfig                  mes;

    /**
     * @brief 从JSON文件加载配置
     * @param filePath  配置文件路径
     * @return true=成功, false=文件不存在或格式错误
     */
    bool loadFromFile(const std::string& filePath);

    /**
     * @brief 将配置保存到JSON文件
     * @param filePath  目标路径（为空则写回原路径）
     */
    bool saveToFile(const std::string& filePath) const;

    /**
     * @brief 返回所有已启用的通道
     */
    std::vector<const ChannelConfig*> enabledChannels() const;

    /**
     * @brief 当前加载的文件路径（用于保存时回写）
     */
    std::string currentFilePath;
};
