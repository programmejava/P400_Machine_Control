# P400 烧录机台控制程序

基于 **C++17 + Qt6** 开发的多通道离线烧录机台控制系统，运行于树莓派5（或其他 Linux SBC）。
通过 GPIO / 串口与正点原子 P400 离线烧录器通信，支持最多 4 路通道并发烧录、烧录记录持久化、MES 上报等功能。

---

## 目录

1. [功能概述](#功能概述)
2. [系统架构](#系统架构)
3. [GPIO 信号协议](#gpio-信号协议)
4. [串口机台协议](#串口机台协议)
5. [配置文件详解](#配置文件详解)
6. [平台移植指南](#平台移植指南)
7. [编译与部署](#编译与部署)
8. [运行说明](#运行说明)
9. [UI 功能说明](#ui-功能说明)
10. [数据库与统计](#数据库与统计)
11. [自定义数据格式](#自定义数据格式)
12. [MES 接口](#mes-接口)
13. [常见问题](#常见问题)

---

## 功能概述

| 功能                | 说明                                                         |
| ------------------- | ------------------------------------------------------------ |
| **多通道控制**      | 最多 4 路通道（A/B/C/D）独立烧录，互不干扰                   |
| **GPIO 模式**       | 支持 P400 GPIO 信号模式 1~4，对应手册第 6 章                 |
| **串口模式**        | 支持 P400 串口机台模式，可下发自定义数据                     |
| **自定义数据**      | 支持日期、序号占位符自动生成 SN 等烧录数据                   |
| **烧录记录**        | 每次烧录结果写入 SQLite 数据库，可按通道/时间范围查询        |
| **统计报表**        | 内置统计对话框，显示总数/通过/失败/良率                      |
| **MES 上报**        | 烧录完成后可向 HTTP 接口上报结果（可选）                     |
| **平台可移植**      | 运行时按配置选择 lgpio / libgpiod 后端，无需重新编译         |
| **仿真模式**        | mock 后端，可在无 GPIO 硬件的 PC 上开发调试                  |

---

## 系统架构

```
┌─────────────────────────────────────────────────┐
│                    UI 层                         │
│  MainWindow  ChannelWidget  LogPanel             │
│  SettingsDialog  StatisticsDialog                │
└──────────────────┬──────────────────────────────┘
                   │ Qt Signal/Slot
┌──────────────────▼──────────────────────────────┐
│                  Core 层                         │
│  ChannelManager  BurnerController(×N)            │
│  P400GpioSignal  P400SerialProtocol              │
│  MachineConfig                                   │
└────────┬─────────────────────┬───────────────────┘
         │                     │
┌────────▼───────┐   ┌─────────▼──────┐
│   HAL 层       │   │  通信/数据库层  │
│  IGpioHal      │   │  SerialComm    │
│  ├─RpiGpioHal  │   │  DatabaseManager│
│  ├─GpiodHal    │   └────────────────┘
│  └─MockGpioHal │
│  PlatformPinMapper│
└────────────────┘
```

### 核心组件说明

| 组件                  | 职责                                                    |
| --------------------- | ------------------------------------------------------- |
| `ChannelManager`      | 多通道协调，GPIO HAL 生命周期，串口响应路由              |
| `BurnerController`    | 单通道状态机，轮询 STAT 引脚，超时管理                  |
| `P400GpioSignal`      | 封装 CTRL 触发与 STAT1/2/3 状态解析                     |
| `P400SerialProtocol`  | 串口命令帧构造与响应解析                                |
| `IGpioHal`            | GPIO 硬件抽象接口                                       |
| `PlatformPinMapper`   | 逻辑引脚号 → (gpiochip, offset) 映射，平台可移植核心    |
| `DatabaseManager`     | SQLite 烧录记录增删查                                   |

---

## GPIO 信号协议

基于《P400 用户手册》第 6 章"机台信号"。

### 引脚定义

| 引脚    | 方向（相对主控） | 说明                              |
| ------- | --------------- | --------------------------------- |
| `CTRL`  | 输出            | 烧录触发，拉低 ≥200ms 后拉高      |
| `STAT1` | 输入            | 状态信号 1                        |
| `STAT2` | 输入            | 状态信号 2                        |
| `STAT3` | 输入            | 状态信号 3（烧录中 / 完成标志）   |

### GPIO 模式说明（`gpio_signal_mode`）

#### 模式 1（推荐）

| STAT1 | STAT2 | STAT3 | 含义         |
| :---: | :---: | :---: | ------------ |
|   0   |   0   |   0   | 空闲（Idle） |
|   0   |   0   |   1   | 烧录中（Busy）|
|   1   |   0   |   0   | 成功（Pass） |
|   0   |   1   |   0   | 失败（Fail） |

> 0 = 低电平，1 = 高电平

#### 模式 2

| STAT3 | 含义              |
| :---: | ----------------- |
|   高  | 烧录中            |
|   低  | 完成（需看 STAT1）|

STAT1=高 → Pass，STAT1=低 → Fail

#### 模式 3 / 4

STAT1/STAT2 用作复合编码，详见手册第 6.3 节。

### 状态机流程

```
Idle
 └── startBurn()
      ↓
  Triggering（拉低 CTRL ≥200ms）
      ↓ STAT3 变低（超时 1s）
  Burning（等待烧录完成）
      ↓ STAT3 变高（超时 60s）
  ResultCheck
      ├── STAT1=高 → Pass ✓
      └── STAT2=高 → Fail ✗
```

轮询间隔：100ms（`kPollIntervalMs`）

---

## 串口机台协议

基于《P400 用户手册》第 7 章"机台信号"串口模式。

### 连接参数

| 参数  | 值        |
| ----- | --------- |
| 波特率 | 115200   |
| 数据位 | 8        |
| 停止位 | 1        |
| 校验  | None      |
| 行尾  | `\r\n`   |

### 命令帧格式

**启动烧录：**
```
`P{自定义数据}\r\n
```
例：`` `PSN20260502000001\r\n ``

**查询结果：**
```
`C{通道}{ID}\r\n
```
例：`` `CA0\r\n `` （查询通道 A）

**P400 响应：**
```
`C{通道}-{数据}-{结果}
```
- 结果 `1` = 成功，`0` = 失败
- 例：`` `CA-SN20260502000001-1 ``

### 串口模式流程

```
发送 `P{data}\r\n
    ↓ 等待 500ms
发送 `CA0\r\n
    ↓ 解析响应
判断成功/失败
```

---

## 配置文件详解

配置文件路径：`config/machine_config.json`（程序工作目录下）；
若不存在，则回退到系统用户数据目录。

```jsonc
{
  // GPIO 信号模式，1~4，对应手册中的模式
  "gpio_signal_mode": 1,

  // 平台标识，决定引脚号如何映射到 gpiochip 和 offset
  // 可选值：rpi5 | rpi4 | rk3588 | h616 | s905 | generic
  "gpio_platform": "rpi5",

  // GPIO 后端选择（运行时生效，无需重新编译）
  // 可选值：auto | lgpio | gpiod | mock
  // auto = RPi 自动选 lgpio，其他 SBC 选 gpiod
  "gpio_backend": "auto",

  // 通道配置，最多 4 路（A/B/C/D）
  "channels": [
    {
      "id": "A",
      "enabled": true,
      "gpio_ctrl":  17,   // BCM 编号（RPi）或逻辑编号（其他平台）
      "gpio_stat1": 27,
      "gpio_stat2": 22,
      "gpio_stat3": 23
    },
    {
      "id": "B",
      "enabled": true,
      "gpio_ctrl":  24,
      "gpio_stat1": 25,
      "gpio_stat2": 5,
      "gpio_stat3": 6
    },
    {
      "id": "C",
      "enabled": false,
      "gpio_ctrl":  12,
      "gpio_stat1": 16,
      "gpio_stat2": 20,
      "gpio_stat3": 21
    },
    {
      "id": "D",
      "enabled": false,
      "gpio_ctrl":  26,
      "gpio_stat1": 19,
      "gpio_stat2": 13,
      "gpio_stat3": 6
    }
  ],

  // 串口机台模式（与 GPIO 模式二选一）
  "serial_mode": {
    "enabled": false,
    "port": "/dev/ttyUSB0",
    "baud": 115200
  },

  // 自定义烧录数据（仅串口模式下有效）
  "custom_data": {
    "enabled": false,
    "format": "SN{YYYYMMDD}{seq:06d}",  // 占位符见下方说明
    "start_seq": 1
  },

  // MES 上报接口（可选）
  "mes": {
    "enabled": false,
    "url": "http://mes-server/api/burn",
    "timeout_ms": 3000
  }
}
```

---

## 平台移植指南

### 支持的平台

| `gpio_platform` | 硬件              | `gpio_backend` | 引脚号格式                          |
| --------------- | ----------------- | -------------- | ----------------------------------- |
| `rpi5`          | 树莓派 5          | `lgpio`（推荐）| BCM 编号，如 `17`                   |
| `rpi4`          | 树莓派 4/3/Zero   | `lgpio`        | BCM 编号，如 `17`                   |
| `rk3588`        | NanoPC-T6、香橙派5| `gpiod`        | `bank×1000 + offset`，见下方        |
| `h616`          | 香橙派 Zero2、H616| `gpiod`        | 线性编号（chip0）                    |
| `s905`          | VIM3、S905X       | `gpiod`        | 线性编号（chip0）                    |
| `generic`       | 其他 Linux SBC    | `gpiod`        | `chip×1000 + offset`                |

### RK3588 引脚号编码

```
逻辑引脚号 = bank × 1000 + group × 8 + bit

group: A=0, B=8, C=16, D=24

示例：
  GPIO3_B5  → 3×1000 + 8+5 = 3013
  GPIO0_A7  → 0×1000 + 0+7 =    7
  GPIO1_C2  → 1×1000 + 16+2 = 1018
  GPIO4_D1  → 4×1000 + 24+1 = 4025
```

### 切换平台步骤

1. 修改 `config/machine_config.json`：
   ```json
   "gpio_platform": "rk3588",
   "gpio_backend": "gpiod"
   ```

2. 更新各通道的 `gpio_ctrl`、`gpio_stat1/2/3` 为目标平台引脚号。

3. 重启程序，无需重新编译。

### 强制指定 gpiochip

对于 lgpio 后端，需要在编译时指定默认 chip 编号（也可通过平台映射自动处理）：

```bash
cmake .. -DRPI_GPIOCHIP=0   # RPi3/4 用 gpiochip0
cmake .. -DRPI_GPIOCHIP=4   # RPi5  用 gpiochip4（默认）
```

---

## 编译与部署

### 依赖安装（树莓派 / Debian 系）

```bash
# Qt6
sudo apt install qt6-base-dev qt6-serialport-dev libqt6sql6-sqlite

# GPIO 库（按需安装，均支持）
sudo apt install liblgpio-dev      # lgpio，RPi 官方
sudo apt install libgpiod-dev      # libgpiod v2，通用

# JSON 解析
sudo apt install nlohmann-json3-dev

# 构建工具
sudo apt install cmake ninja-build
```

### 编译

```bash
git clone <repo>
cd BurnFirmwre
mkdir build && cd build

# 标准编译（自动探测已安装的 GPIO 库）
cmake .. -G Ninja
ninja

# 指定树莓派 3/4（gpiochip0）
cmake .. -G Ninja -DRPI_GPIOCHIP=0
ninja
```

### 运行

```bash
cd build
./P400BurnerControl
```

> **GPIO 权限：** 若提示 GPIO 初始化失败，确认当前用户在 `gpio` 组：
> ```bash
> groups       # 应包含 gpio
> ls -la /dev/gpiochip4   # RPi5
> ```
> 若不在 gpio 组：`sudo usermod -aG gpio $USER`（重新登录生效）

### 开机自启（systemd）

```ini
# /etc/systemd/system/p400burner.service
[Unit]
Description=P400 Burner Control
After=graphical.target

[Service]
User=programmejava
Environment=DISPLAY=:0
WorkingDirectory=/home/programmejava/BurnFirmwre/build
ExecStart=/home/programmejava/BurnFirmwre/build/P400BurnerControl
Restart=on-failure

[Install]
WantedBy=graphical.target
```

```bash
sudo systemctl enable p400burner
sudo systemctl start  p400burner
```

---

## 运行说明

### 目录结构（运行时）

```
build/
├── P400BurnerControl     # 可执行文件
├── config/
│   └── machine_config.json   # 机台配置（程序读写）
└── burn_records.db       # SQLite 烧录记录（自动创建）
```

### 首次运行

1. 程序启动后自动读取 `config/machine_config.json`
2. 若配置文件不存在，点击工具栏 **设置** 按钮，配置通道引脚并保存
3. 配置保存后程序自动重新初始化

### GPIO 后端选择（运行时）

编辑 `config/machine_config.json`，修改 `gpio_backend` 字段，重启程序即可：

```json
"gpio_backend": "auto"    // 自动：RPi 用 lgpio，其他用 gpiod
"gpio_backend": "lgpio"   // 强制 lgpio（仅树莓派）
"gpio_backend": "gpiod"   // 强制 gpiod（所有 Linux SBC）
"gpio_backend": "mock"    // 仿真，不操作真实 GPIO
```

---

## UI 功能说明

### 主界面

| 控件          | 功能                                                   |
| ------------- | ------------------------------------------------------ |
| **全部烧录**  | 同时触发所有已启用通道烧录                             |
| **全部复位**  | 将所有通道状态重置为 Idle（异常恢复）                  |
| **统计**      | 打开统计报表对话框                                     |
| **设置**      | 打开配置编辑对话框                                     |

### 通道卡片

每个已启用通道显示一张状态卡片：

| 状态颜色 | 含义           |
| -------- | -------------- |
| 灰色     | Idle（空闲）   |
| 黄色     | 烧录中         |
| 绿色     | 成功（Pass）   |
| 红色     | 失败（Fail）   |
| 橙色     | 错误           |

卡片上显示：通道 ID、当前状态、本次通过/失败计数、最后烧录时间。

### 操作日志

实时显示每条烧录事件，格式：
```
[时间][通道ID] 消息内容
```

### 设置对话框

可配置以下参数：

- **通道表格**：启用/禁用通道，设置 CTRL/STAT1/STAT2/STAT3 引脚
- **GPIO 信号模式**：1~4（对应 P400 手册）
- **串口模式**：端口、波特率
- **自定义数据**：格式字符串、起始序号
- **MES 接口**：URL、超时时间

配置保存后立即重新初始化所有通道，无需重启程序。

---

## 数据库与统计

烧录记录保存在工作目录下的 `burn_records.db`（SQLite）。

### 表结构

```sql
CREATE TABLE burn_records (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    channel_id  TEXT,
    success     INTEGER,   -- 1=Pass, 0=Fail
    custom_data TEXT,
    burn_time   TEXT        -- ISO8601 格式
);
```

### 统计功能

点击主界面 **统计** 按钮：

- 可按通道过滤（或查看全部）
- 可设置时间范围（起止时间）
- 显示：总数、通过数、失败数、良率
- 最近 200 条记录明细

---

## 自定义数据格式

仅在**串口模式 + 自定义数据启用**时有效。

### 占位符

| 占位符          | 示例输出       | 说明                       |
| --------------- | -------------- | -------------------------- |
| `{YYYYMMDD}`    | `20260502`     | 当前日期（年月日）         |
| `{HHMMSS}`      | `103045`       | 当前时间（时分秒）         |
| `{seq:Nd}`      | `000001`       | N 位十进制序号，不足补零   |

### 示例

| 格式字符串                     | 第 1 次输出              |
| ------------------------------ | ------------------------ |
| `SN{YYYYMMDD}{seq:06d}`        | `SN20260502000001`       |
| `PCB{seq:04d}`                 | `PCB0001`                |
| `{YYYYMMDD}-{HHMMSS}-{seq:3d}` | `20260502-103045-001`    |

序号从 `start_seq` 开始，每次烧录成功后自增，重启程序后从配置值重新开始。

---

## MES 接口

烧录完成后，若 `mes.enabled = true`，程序向 `mes.url` 发送 HTTP POST 请求：

```json
POST http://mes-server/api/burn
Content-Type: application/json

{
  "channel":     "A",
  "success":     true,
  "custom_data": "SN20260502000001",
  "burn_time":   "2026-05-02T10:30:45"
}
```

- 超时时间由 `timeout_ms` 控制（默认 3000ms）
- MES 请求失败不影响烧录流程，仅在日志中记录警告
- 需要确保网络连通性

---

## 常见问题

### Q: GPIO 初始化失败，显示"lgpio (RPi5 gpiochip4)"

**原因：** `/dev/gpiochip4` 权限不足，或当前用户不在 `gpio` 组。

**解决：**
```bash
# 确认用户组
groups   # 应包含 gpio

# 添加到 gpio 组
sudo usermod -aG gpio $USER
# 重新登录后生效

# 或临时：
sudo chmod g+rw /dev/gpiochip4
```

---

### Q: 配置文件找不到

程序按以下顺序查找配置文件：
1. `./config/machine_config.json`（程序工作目录）
2. `~/.local/share/P400BurnerControl/machine_config.json`

**解决：** 在 build 目录下运行程序（默认 CWD），或点击 **设置** 保存新配置。

---

### Q: 切换到其他 SBC（如 NanoPC-T6）

1. 安装 `libgpiod-dev`（如未安装则重新编译）
2. 修改配置：
   ```json
   "gpio_platform": "rk3588",
   "gpio_backend":  "gpiod"
   ```
3. 按 RK3588 引脚编码修改各通道引脚号
4. 重启程序

---

### Q: 想在无 GPIO 的 PC 上开发调试

修改配置：
```json
"gpio_backend": "mock"
```
mock 后端会模拟所有 GPIO 操作，`readInput` 始终返回高电平（Pass 状态）。

---

### Q: 烧录超时

| 超时参数          | 默认值  | 说明                              |
| ----------------- | ------- | --------------------------------- |
| 触发超时          | 1000ms  | 等待 STAT3 变低的最长时间         |
| 烧录超时          | 60000ms | 等待烧录完成的最长时间            |
| 轮询间隔          | 100ms   | STAT 引脚读取间隔                 |

如需修改，在 `src/core/BurnerController.h` 中调整 `kTriggerTimeoutMs` / `kBurnTimeoutMs`。

---

## 版本信息

| 项目         | 版本         |
| ------------ | ------------ |
| 程序版本     | v1.0.0       |
| Qt           | 6.8+         |
| lgpio        | 0.2.2        |
| libgpiod     | v2.2.1（v2 API）|
| nlohmann/json| 3.11.3       |
| CMake        | ≥ 3.20       |
| C++ 标准     | C++17        |
