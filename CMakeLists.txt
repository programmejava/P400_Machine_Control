cmake_minimum_required(VERSION 3.20)
project(P400BurnerControl VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ── GPIO 后端（运行时可切换，编译时链接所有可用库）──────────
# 编译时自动探测 lgpio / gpiod，两者都找到时同时链接；
# 运行时通过 machine_config.json 的 gpio_backend 字段选择。
# RPi lgpio 后端默认 gpiochip4（RPi5），可用 -DRPI_GPIOCHIP=0 覆盖为 RPi3/4
set(RPI_GPIOCHIP "4" CACHE STRING "gpiochip number for lgpio backend (4=RPi5, 0=RPi3/4)")

# ── 查找依赖 ─────────────────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS
    Core Widgets SerialPort Sql Network Concurrent)

find_package(nlohmann_json 3.2.0 REQUIRED)

# 探测 lgpio（可选）
find_library(LGPIO_LIB lgpio)
if(LGPIO_LIB)
    message(STATUS "Found lgpio: ${LGPIO_LIB}  [HAS_LGPIO=1]")
else()
    message(STATUS "lgpio not found — lgpio backend disabled")
endif()

# 探测 libgpiod（可选）
find_library(GPIOD_LIB gpiod)
find_path(GPIOD_INCLUDE gpiod.h)
if(GPIOD_LIB)
    message(STATUS "Found libgpiod: ${GPIOD_LIB}  [HAS_GPIOD=1]")
else()
    message(STATUS "libgpiod not found — gpiod backend disabled")
endif()

# ── 源文件 ────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp

    # HAL 层
    src/hal/RpiGpioHal.cpp
    src/hal/MockGpioHal.cpp
    src/hal/GpiodHal.cpp
    src/hal/PlatformPinMapper.cpp
    src/hal/GpioHalFactory.cpp

    # Core 层
    src/core/MachineConfig.cpp
    src/core/P400GpioSignal.cpp
    src/core/P400SerialProtocol.cpp
    src/core/BurnerController.cpp
    src/core/ChannelManager.cpp

    # 通信层
    src/communication/SerialComm.cpp

    # 数据库层
    src/database/DatabaseManager.cpp

    # UI 层
    src/ui/MainWindow.cpp
    src/ui/ChannelWidget.cpp
    src/ui/LogPanel.cpp
    src/ui/StatisticsDialog.cpp
    src/ui/SettingsDialog.cpp
)

set(HEADERS
    src/hal/IGpioHal.h
    src/hal/RpiGpioHal.h
    src/hal/MockGpioHal.h
    src/hal/GpiodHal.h
    src/hal/PlatformPinMapper.h

    src/core/MachineConfig.h
    src/core/P400GpioSignal.h
    src/core/P400SerialProtocol.h
    src/core/BurnerController.h
    src/core/ChannelManager.h

    src/communication/SerialComm.h

    src/database/DatabaseManager.h

    src/ui/MainWindow.h
    src/ui/ChannelWidget.h
    src/ui/LogPanel.h
    src/ui/StatisticsDialog.h
    src/ui/SettingsDialog.h
)

qt6_add_resources(RESOURCES resources/resources.qrc)

add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${HEADERS}
    ${RESOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    APP_VERSION="${PROJECT_VERSION}"
    RPI_GPIOCHIP=${RPI_GPIOCHIP}
)

# 按探测结果定义宏 + 链接
if(LGPIO_LIB)
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAS_LGPIO=1)
    target_link_libraries(${PROJECT_NAME} PRIVATE ${LGPIO_LIB})
endif()

if(GPIOD_LIB)
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAS_GPIOD=1)
    target_link_libraries(${PROJECT_NAME} PRIVATE ${GPIOD_LIB})
    if(GPIOD_INCLUDE)
        target_include_directories(${PROJECT_NAME} PRIVATE ${GPIOD_INCLUDE})
    endif()
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::SerialPort
    Qt6::Sql
    Qt6::Network
    Qt6::Concurrent
    nlohmann_json::nlohmann_json
)

# ── 将 config/ 拷贝到构建目录（运行时需要）────────────────────
file(COPY ${CMAKE_SOURCE_DIR}/config
     DESTINATION ${CMAKE_BINARY_DIR})

# ── 安装 ─────────────────────────────────────────────────────
install(TARGETS ${PROJECT_NAME} DESTINATION bin)
install(FILES config/machine_config.json DESTINATION etc/p400burner)
