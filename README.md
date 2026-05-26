# SD2 PrintSphere v4.0

3D 打印机状态显示屏，运行在 ESP8266（NodeMCU）+ 240×240 TFT 上，通过 Home Assistant API 获取实时打印数据。

## 硬件要求
SD2 小电视
https://oshwhub.com/Q21182889/esp-xiao-dian-shi
- ESP8266 (NodeMCU 1.0)
- ST7789 240×240 TFT 显示屏


## 快速开始

### 1. 安装 VS Code + PlatformIO

在 VS Code 扩展市场搜索 **PlatformIO IDE** 并安装。

### 2. 修改配置

打开 `src/config.h`，填入你的信息：

```cpp
#define WIFI_SSID     "你的WiFi名"
#define WIFI_PASSWORD "你的WiFi密码"
#define HA_HOST       "你的HA_IP地址"    // 如 192.168.1.100
#define HA_TOKEN      "你的HA长期访问令牌"  // HA → 用户资料 → 长期访问令牌
#define PRINTER_ID    "你的打印机实体ID"    // 如 unknown_xxx
```

### 3. 烧录

- 用 USB 线连接 ESP8266
- 在 PlatformIO 底部工具栏点击 **Upload**（→ 箭头）
- 等待编译和烧录完成（首次约 2-3 分钟，后续约 30 秒）

## Home Assistant 实体要求

固件通过 Home Assistant REST API 读取以下实体：

| 实体名 | 说明 |
|-------|------|
| `sensor.xxx_print_progress` | 打印进度（百分比） |
| `sensor.xxx_print_status` | 打印状态（printing/paused/finish/error/idle） |
| `sensor.xxx_nozzle_temp` | 热端温度（°C） |
| `sensor.xxx_bed_temp` | 热床温度（°C） |
| `sensor.xxx_current_layer` | 当前层数 |
| `sensor.xxx_total_layer_count` | 总层数 |
| `sensor.xxx_remaining_time` | 剩余时间 |


## 目录结构

```
sd2-printsphere-v4.0/
├── platformio.ini      # PlatformIO 项目配置
├── include/
│   └── User_Setup.h    # TFT 显示配置（SPI 27MHz）
├── src/
│   ├── main.cpp        # 主固件代码
│   └── config.h        # ⭐ 用户配置（必须修改）
└── README.md
```
