# esp32-led-webctrl

ESP32-S3 灯环网页控制器：手机浏览器打开板子的 IP，就能切换灯环颜色。
板上接了 AHT20，页面里会显示读到的室温。

| 接线 | 点亮 |
| --- | --- |
| <img src="docs/wire.jpg" width="360" alt="接线"> | <img src="docs/lit.jpg" width="360" alt="点亮"> |

## 硬件
- ESP32-S3-DevKitC-1
- 12 颗 WS2812 灯环，数据线接 GPIO5
- AHT20 温湿度传感器（I²C）
- 外部 5V 供电（灯环单独供电，与板子共地）

## 目录
- `esp32-led-web-ctrl/` 固件工程（PlatformIO），其中 `example/` 是早期两个版本
- `docs/` 接线与点亮照片、排查记录

## 怎么跑
1. 装 VS Code + PlatformIO
2. 用 PlatformIO 打开 `esp32-led-web-ctrl/`
3. 把 `src/main.cpp` 第 12–13 行的 `your id` / `your password` 换成你的 WiFi
4. `pio run -t upload`，串口监视器 115200 会打印 IP

## 接口
- `GET /` 返回控制页；同时读 AHT20，把温度显示在页面上
- `POST /light/ctrl`，body 为 `blue` / `green` / `red` / `off`

## 踩过的坑
- 灯环直接接板子的 5V 不亮。万用表测得该脚只有约 2V（拔掉负载仍是 2V），
  判定是板子的 5V 输出带不动 → 改用外部 5V 供电、与板子共地，问题消失。
  完整排查过程见 [docs/5v-pin-only-2v.md](docs/5v-pin-only-2v.md)。
- 一开始在 `loop()` 里加 `delay()`，网页上点按钮没反应：
  `delay` 会卡住 `Server.handleClient()`。改成 loop 里只跑 `handleClient()`。

## 已知限制 / 下一步
- 按温度自动变色（≥27°C 红／否则绿）已经写好，但暂时注释掉了，等传感器稳一点再打开
- 只有四种颜色，下一步改成任意 RGB（网页取色器 → `/light/ctrl` 收 r/g/b）
- 目前只控灯，还没有记录数据
