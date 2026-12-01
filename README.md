# esp32-led-webctrl

ESP32-S3 做的桌面灯环：手机浏览器连上板子的 IP，点按钮切颜色、跑特效；另有一个自动模式，按 AHT20 读到的室温换颜色。

## 硬件

| 器件 | 型号 | 接法 |
| --- | --- | --- |
| 主控 | ESP32-S3-DevKitC-1 | — |
| 灯环 | 12 颗 WS2812 | DIN → GPIO5 |
| 温湿度 | AHT20 | I²C（板子默认 SDA/SCL） |
| 供电 | 外部 5V | 灯环单独供电，与板子共地 |



## 怎么跑

1. 装 VS Code 和 PlatformIO 插件
2. 打开 `esp32-led-webctrl/`
3. 改 `src/main.cpp` 第 12–13 行的 `id`、`password` 为你的 Wi-Fi
4. `pio run -t upload`，串口监视器 115200，看打印出来的 IP

## 网页

| 路径 | 方法 | body / 说明 |
| --- | --- | --- |
| `/` | GET | 入口页：Blue / Green / Red 三个链接，off / auto 两个按钮 |
| `/light/ctrl/blue`（green、red 同） | GET | 对应颜色的特效页，页里是对撞 / 拖尾 / 关闭 |
| `/light/ctrl` | POST | 纯文本 body：`off` 灭灯并退出自动；`auto` 交回温度控制 |
| `/light/effect` | POST | 纯文本 body：`zhuang` 对撞；`tuowei` 拖尾；`off` 熄灭 |

## 自动模式

开机默认进入。每秒读一次 AHT20：低于 20°C 亮蓝、20–30°C 亮绿、30°C 及以上亮红。点 off 或点任一个颜色页都会退出自动。

## 已知限制

- 温度只用来决定颜色，页面上不显示读数
- AHT20 读取失败时温度按 0 处理，会一直亮蓝灯，没有提示
- 颜色页只切换状态，要在页里点特效才真正点亮
- 亮度写死 20/255

## 目录

```
esp32-led-webctrl/
├── platformio.ini
├── src/main.cpp          网页、接口与灯效都在这里
└── example/              早期两个独立测试程序
docs/                     接线与点亮照片、5V 排查记录
```

## 踩坑

- 灯环不亮，万用表量到板子 5V 引脚只有约 2V，改独立供电后正常（板子本身没换）
- `loop()` 里放 `delay()` 会卡住 `Server.handleClient()`，网页点按明显延迟；现在 loop 只跑 `handleClient()`，定时靠 `millis()` 差值
