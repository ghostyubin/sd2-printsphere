// ============================================================
// SD2 PrintSphere — 用户配置
// 修改这里的信息以匹配你的环境
// ============================================================

#ifndef CONFIG_H
#define CONFIG_H

// ----- WiFi -----
#define WIFI_SSID     "你的WiFi名"
#define WIFI_PASSWORD "你的WiFi密码"

// ----- Home Assistant -----
#define HA_HOST       "你的HA_IP地址"
#define HA_PORT       8123

// 重要: 在 Home Assistant 中创建长期访问令牌
// 路径: HA → 用户资料 → 长期访问令牌 → 创建令牌
// 将令牌粘贴到下面:
#define HA_TOKEN      "你的HA长期访问令牌"

// ----- 打印机实体前缀 -----
// 在 HA 开发者工具中查找: sensor.xxx_print_progress
#define PRINTER_ID    "你的打印机实体ID"

// ----- GPIO -----
#define PIN_BUTTON    4     // GPIO4 (D2) — SD2 唯一按键

// ----- 轮询间隔 (毫秒) -----
#define POLL_PROGRESS  2000  // 进度 & 状态 (快速)
#define POLL_TEMP      5000  // 温度
#define POLL_CHECK    15000  // 在线状态 & 错误

// ----- 显示刷新间隔 -----
#define DISPLAY_REFRESH 2000

#endif
