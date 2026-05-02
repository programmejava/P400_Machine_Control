#include "hal/IGpioHal.h"
#include "hal/MockGpioHal.h"
#include "hal/PlatformPinMapper.h"

#ifdef HAS_LGPIO
#  include "hal/RpiGpioHal.h"
#endif
#ifdef HAS_GPIOD
#  include "hal/GpiodHal.h"
#endif

std::unique_ptr<IGpioHal> createGpioHal(const std::string& platform,
                                         const std::string& backend)
{
    // mock 总是可用
    if (backend == "mock" || platform == "mock") {
        return std::make_unique<MockGpioHal>();
    }

    // 解析 "auto" 为具体后端
    std::string resolved = backend;
    if (resolved == "auto") {
#if defined(HAS_LGPIO)
        // RPi 平台优先用 lgpio，其他用 gpiod
        resolved = (platform == "rpi5" || platform == "rpi4") ? "lgpio" : "gpiod";
#elif defined(HAS_GPIOD)
        resolved = "gpiod";
#else
        resolved = "mock";  // 没有硬件库，回退 mock
#endif
    }

#ifdef HAS_LGPIO
    if (resolved == "lgpio") {
#ifndef RPI_GPIOCHIP
#  define RPI_GPIOCHIP 4
#endif
        return std::make_unique<RpiGpioHal>(RPI_GPIOCHIP);
    }
#endif

#ifdef HAS_GPIOD
    if (resolved == "gpiod") {
        PinMapper mapper = makePinMapper(platform);
        return std::make_unique<GpiodHal>(std::move(mapper), platform);
    }
#endif

    // 请求的后端没有编译进来，回退 mock 并记录日志
    return std::make_unique<MockGpioHal>();
}

