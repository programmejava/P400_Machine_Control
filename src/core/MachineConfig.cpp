#include "MachineConfig.h"
#include <fstream>
#include <stdexcept>

using json = nlohmann::json;

// ── ChannelConfig ────────────────────────────────────────────
static ChannelConfig channelFromJson(const json& j)
{
    ChannelConfig c;
    c.id         = j.value("id",         "?");
    c.enabled    = j.value("enabled",    false);
    c.gpio_ctrl  = j.value("gpio_ctrl",  -1);
    c.gpio_stat1 = j.value("gpio_stat1", -1);
    c.gpio_stat2 = j.value("gpio_stat2", -1);
    c.gpio_stat3 = j.value("gpio_stat3", -1);
    return c;
}

static json channelToJson(const ChannelConfig& c)
{
    return {
        {"id",         c.id},
        {"enabled",    c.enabled},
        {"gpio_ctrl",  c.gpio_ctrl},
        {"gpio_stat1", c.gpio_stat1},
        {"gpio_stat2", c.gpio_stat2},
        {"gpio_stat3", c.gpio_stat3}
    };
}

// ── MachineConfig::loadFromFile ──────────────────────────────
bool MachineConfig::loadFromFile(const std::string& filePath)
{
    std::ifstream f(filePath);
    if (!f.is_open()) return false;

    json j;
    try {
        f >> j;
    } catch (...) {
        return false;
    }

    currentFilePath = filePath;
    gpioSignalMode  = j.value("gpio_signal_mode", 1);
    gpioPlatform    = j.value("gpio_platform",    "rpi5");
    gpioBackend     = j.value("gpio_backend",     "auto");

    channels.clear();
    if (j.contains("channels") && j["channels"].is_array()) {
        for (const auto& ch : j["channels"])
            channels.push_back(channelFromJson(ch));
    }

    if (j.contains("serial_mode")) {
        const auto& s = j["serial_mode"];
        serialMode.enabled = s.value("enabled", false);
        serialMode.port    = s.value("port",    "/dev/ttyUSB0");
        serialMode.baud    = s.value("baud",    115200);
    }

    if (j.contains("custom_data")) {
        const auto& d = j["custom_data"];
        customData.enabled  = d.value("enabled",    false);
        customData.format   = d.value("format",     "SN{YYYYMMDD}{seq:06d}");
        customData.startSeq = d.value("start_seq",  1);
    }

    if (j.contains("mes")) {
        const auto& m = j["mes"];
        mes.enabled   = m.value("enabled",    false);
        mes.url       = m.value("url",        "http://mes-server/api/burn");
        mes.timeoutMs = m.value("timeout_ms", 3000);
    }

    return true;
}

// ── MachineConfig::saveToFile ────────────────────────────────
bool MachineConfig::saveToFile(const std::string& filePath) const
{
    const std::string& target = filePath.empty() ? currentFilePath : filePath;
    if (target.empty()) return false;

    json j;
    j["gpio_signal_mode"] = gpioSignalMode;
    j["gpio_platform"]    = gpioPlatform;
    j["gpio_backend"]     = gpioBackend;

    json chArr = json::array();
    for (const auto& ch : channels)
        chArr.push_back(channelToJson(ch));
    j["channels"] = chArr;

    j["serial_mode"] = {
        {"enabled", serialMode.enabled},
        {"port",    serialMode.port},
        {"baud",    serialMode.baud}
    };

    j["custom_data"] = {
        {"enabled",   customData.enabled},
        {"format",    customData.format},
        {"start_seq", customData.startSeq}
    };

    j["mes"] = {
        {"enabled",    mes.enabled},
        {"url",        mes.url},
        {"timeout_ms", mes.timeoutMs}
    };

    std::ofstream f(target);
    if (!f.is_open()) return false;
    f << j.dump(2);
    return true;
}

// ── MachineConfig::enabledChannels ───────────────────────────
std::vector<const ChannelConfig*> MachineConfig::enabledChannels() const
{
    std::vector<const ChannelConfig*> result;
    for (const auto& ch : channels)
        if (ch.enabled) result.push_back(&ch);
    return result;
}
