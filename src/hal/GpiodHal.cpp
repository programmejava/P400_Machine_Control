#include "GpiodHal.h"

// libgpiod v2 API（2.0+ 完全重写，与 v1 不兼容）
#ifdef HAS_GPIOD
#include <gpiod.h>
#include <cstdio>   // snprintf
#endif

// ── 构造 / 析构 ───────────────────────────────────────────────
GpiodHal::GpiodHal(PinMapper mapper, std::string platformName)
    : m_mapper(std::move(mapper))
    , m_platformName(std::move(platformName))
{
}

GpiodHal::~GpiodHal()
{
    cleanup();
}

// ── init / cleanup ────────────────────────────────────────────
bool GpiodHal::init()
{
#ifdef HAS_GPIOD
    return true;   // gpiochip 按需延迟打开
#else
    return false;
#endif
}

void GpiodHal::cleanup()
{
#ifdef HAS_GPIOD
    for (auto& [pin, req] : m_requests) {
        if (req) gpiod_line_request_release(req);
    }
    m_requests.clear();

    for (auto& [chipNum, chip] : m_chips) {
        if (chip) gpiod_chip_close(chip);
    }
    m_chips.clear();
#endif
}

// ── 私有：按需打开 gpiochip ───────────────────────────────────
struct gpiod_chip* GpiodHal::getOrOpenChip(int chipNum)
{
#ifdef HAS_GPIOD
    auto it = m_chips.find(chipNum);
    if (it != m_chips.end()) return it->second;

    char path[32];
    snprintf(path, sizeof(path), "/dev/gpiochip%d", chipNum);
    struct gpiod_chip* chip = gpiod_chip_open(path);
    if (!chip) return nullptr;
    m_chips[chipNum] = chip;
    return chip;
#else
    (void)chipNum;
    return nullptr;
#endif
}

// ── 私有：申请单引脚 line_request（v2 核心流程）──────────────
void GpiodHal::requestLine(int pin, bool isOutput)
{
#ifdef HAS_GPIOD
    // 释放已有的 request
    auto it = m_requests.find(pin);
    if (it != m_requests.end() && it->second) {
        gpiod_line_request_release(it->second);
        m_requests.erase(it);
    }

    auto [chipNum, offset] = m_mapper(pin);
    struct gpiod_chip* chip = getOrOpenChip(chipNum);
    if (!chip) return;

    // v2: line_settings → line_config → request_config → chip_request_lines
    struct gpiod_line_settings* settings = gpiod_line_settings_new();
    if (!settings) return;

    if (isOutput) {
        gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_OUTPUT);
        gpiod_line_settings_set_output_value(settings, GPIOD_LINE_VALUE_ACTIVE);
    } else {
        gpiod_line_settings_set_direction(settings, GPIOD_LINE_DIRECTION_INPUT);
        gpiod_line_settings_set_bias(settings, GPIOD_LINE_BIAS_PULL_UP);
    }

    struct gpiod_line_config* line_cfg = gpiod_line_config_new();
    if (!line_cfg) {
        gpiod_line_settings_free(settings);
        return;
    }
    unsigned int off = static_cast<unsigned int>(offset);
    gpiod_line_config_add_line_settings(line_cfg, &off, 1, settings);
    gpiod_line_settings_free(settings);

    struct gpiod_request_config* req_cfg = gpiod_request_config_new();
    if (!req_cfg) {
        gpiod_line_config_free(line_cfg);
        return;
    }
    gpiod_request_config_set_consumer(req_cfg, "p400burner");

    struct gpiod_line_request* req =
        gpiod_chip_request_lines(chip, req_cfg, line_cfg);

    gpiod_request_config_free(req_cfg);
    gpiod_line_config_free(line_cfg);

    if (req) m_requests[pin] = req;
#else
    (void)pin; (void)isOutput;
#endif
}

// ── configOutput ─────────────────────────────────────────────
void GpiodHal::configOutput(int pin)
{
    requestLine(pin, true);
}

// ── configInput ──────────────────────────────────────────────
void GpiodHal::configInput(int pin)
{
    requestLine(pin, false);
}

// ── setOutput ────────────────────────────────────────────────
void GpiodHal::setOutput(int pin, bool high)
{
#ifdef HAS_GPIOD
    auto it = m_requests.find(pin);
    if (it == m_requests.end() || !it->second) return;

    auto [chipNum, offset] = m_mapper(pin);
    unsigned int off = static_cast<unsigned int>(offset);
    gpiod_line_request_set_value(it->second, off,
        high ? GPIOD_LINE_VALUE_ACTIVE : GPIOD_LINE_VALUE_INACTIVE);
#else
    (void)pin; (void)high;
#endif
}

// ── readInput ────────────────────────────────────────────────
bool GpiodHal::readInput(int pin)
{
#ifdef HAS_GPIOD
    auto it = m_requests.find(pin);
    if (it == m_requests.end() || !it->second) return false;

    auto [chipNum, offset] = m_mapper(pin);
    unsigned int off = static_cast<unsigned int>(offset);
    enum gpiod_line_value val = GPIOD_LINE_VALUE_INACTIVE;
    // v2 用 get_values_subset 读单个引脚
    if (gpiod_line_request_get_values_subset(it->second, 1, &off, &val) < 0)
        return false;
    return val == GPIOD_LINE_VALUE_ACTIVE;
#else
    (void)pin;
    return false;
#endif
}

// ── backendName ───────────────────────────────────────────────
std::string GpiodHal::backendName() const
{
    return "gpiod-v2(" + m_platformName + ")";
}

