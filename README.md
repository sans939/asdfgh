# esp32-led-webctrl

ESP32-S3 灯环网页控制器：手机浏览器打开板子的 IP，点按钮切换灯环颜色。
板上接了 AHT20 温湿度传感器，代码里已初始化并读取，但温度还没有显示到页面上。

接线与点亮的照片放在 `docs/` 下：`wire.jpg`、`lit.jpg`。

## 硬件
- ESP32-S3-DevKitC-1
- 12 颗 WS2812 灯环，数据线接 GPIO5
- AHT20 温湿度传感器（I²C）
- 外部 5V 供电，灯环与板子共地

## 目录
- `esp32-led-web-ctrl/` 固件工程（PlatformIO）
  - `src/main.cpp` 固件源码
  - `example/` 两个单独的测试程序：`温度打印测试`、`灯环测试`（文件名原本没有扩展名）
- `docs/` 接线与点亮的照片、5V 排查记录

## 怎么跑
1. 装 VS Code + PlatformIO
2. 用 PlatformIO 打开 `esp32-led-web-ctrl/`
3. 把 `src/main.cpp` 第 12–13 行的 `your id` / `your password` 换成 WiFi 名称和密码
4. `pio run -t upload`，串口监视器 115200 会打印 IP

## 接口
- `GET /` 返回控制页，页面上 4 个按钮：blue / green / red / off
- `POST /light/ctrl`，body 为 `blue` / `green` / `red` / `off`

## 踩过的坑
- 灯环直接接板子的 5V 不亮。万用表测得该脚约 2V（拔掉负载仍是 2V），判定板子的 5V 输出带不动
  → 改用外部 5V 供电、与板子共地，问题消失。完整排查过程见 [docs/5v-pin-only-2v.md](docs/5v-pin-only-2v.md)。
- 一开始在 `loop()` 里加 `delay()`，网页上点按钮没反应：
  `delay` 会卡住 `Server.handleClient()`。改成 loop 里只跑 `handleClient()`。

## 已知限制
- 温度：`GET /` 里调了 `aht.getEvent()`，但返回值没被用上；按温度变色的那段代码（≥27°C 红／否则绿）
  整块注释着，没有启用。页面不显示温度。
- 只有四种颜色，还没有任意 RGB（取色器 → `/light/ctrl` 收 r/g/b）。
- 只控灯，没有记录数据。
