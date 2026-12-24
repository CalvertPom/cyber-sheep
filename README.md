# 赛博羊圈 CyberSheep

把三只黑皮白毛的小羊放在桌面，透过 45° 分光棱镜看起来像浮在半空；手机浏览器即可撸羊、喂食、看四季变化，不需要 App 或云服务。ESP32-S3 + ST7789 彩屏 + 30 mm 分光棱镜，全程免焊接、杜邦线直插。

**[打开浏览器烧录](https://calvertpom.github.io/cyber-sheep/) · [下载稳定固件](https://github.com/CalvertPom/cyber-sheep/releases/latest) · [详细烧录说明](FLASHING.md) · [从买到玩（图文指引）](docs/从买到玩.html)**

![赛博羊圈游戏界面：棱镜屏幕画面与手机网页控制台](docs/images/ui-overview.png)

当前稳定版 **V1 / SHEEP_STABLE_V1**，已在 ESP32-S3 N16R8 + 1.54 英寸 ST7789 240×240 上实机验证，帧缓冲整屏推送、固定 25 FPS，画面稳定不闪烁。

## 可以做什么

三只黑皮白毛羊（黑脸黑腿、白毛、白心臀斑）按远小近大错位排布，各自独立溜达、长毛、排便，羊不会死：

- **喂食**：从空中丢下 4–5 根胡萝卜，三只羊加速跑过去逐根吃掉；吃完每只兴奋连叫 2–3 声「咩~」（头顶 `BAA~` 气泡 + 嘴边声波 + 音符 + 轻跳）。
- **撸羊**：眯眼享受，沿椭圆轨迹开心跑一圈，弹跳并一路飘爱心。
- **拍屁股**：阻尼正弦 Q 弹形变、呆萌回头、白绒毛飘絮。
- **剪羊毛**：羊毛四档只变长度，剪毛后喂饱才会重新长回当前季度档位。
- **清理**：拉出棕黄色一圈圈盘绕的便便（带落地动画），点「清便便」或点屏幕上的便便即可清理。
- **四季与天气**：一年 = 4 天，现实 1 天 = 1 季度；树干立在羊群中间，草地四季均保持明亮青草色，天空保持黑底以维持棱镜下的悬浮感。天气按季节自动变化，网页可点「当季天气」直选，板载 BOOT 键长按也可切换。
- **手机网页互动**：选羊、点部位、按钮操作、指定当季天气，全部资源嵌在固件里；首次打开自动同步手机时间，断电重开补算离线成长。

> **硬件未配扬声器**：「咩~」叫声以气泡、声波与连跳的画面形式呈现，不会发出真实声音。分光棱镜呈现的是佩珀尔幻象**悬浮虚像，不是真 3D 立体模型**，最佳观看角度固定；黑底天空配合明亮青草地，棱镜下观感更像「浮在半空的一块小草皮舞台」。

## 硬件与接线

预编译固件针对 **ESP32-S3 N16R8（16MB Flash / 8MB OPI PSRAM）** 和 **ST7789 SPI 240×240**。不是通用 ESP32 固件，不适用于 SSD1306 OLED 或 10P 排线屏。屏幕需为**已焊排针的 8 针模块**，板子需为**已焊排针**版本，靠母对母杜邦线直插，无需电烙铁。

| 屏幕标识 | ESP32-S3 引脚 |
| --- | --- |
| GND | GND |
| VCC | 3V3 |
| BL | 3V3 |
| SCL / SCK | GPIO12 |
| SDA / MOSI | GPIO11 |
| RST | GPIO8 |
| DC | GPIO9 |
| CS | GPIO10 |

**断电后接线。** BL 与 VCC 可以共用 3V3，GND 必须接 GND；这里的 SDA/SCL 是 **SPI 数据/时钟**，不是 I²C。本接线与 Pocket Reef V30 实机验证一致，已烧过 Pocket Reef 的板子无需重插线。另需 30×30 mm 5:5 半透半反分光棱镜与一根**能传数据的 Type-C 线**（普通充电版只有供电线芯，灯会亮但电脑认不到 COM 口）。

## 直接烧录

1. 断电按表接好 8 根线，用能传数据的 Type-C 线连接开发板标 **COM** 的接口与电脑。
2. 电脑 Chrome / Edge 打开 **[烧录页面](https://calvertpom.github.io/cyber-sheep/)**，选择串口并安装。首次安装可清空旧数据；更新现有羊圈时不要勾选清空数据，以保留 NVS 存档。
3. 烧录后等待启动，手机连接热点 **CyberSheep**（开放网络，无密码）。
4. 手机浏览器打开 **http://192.168.4.1/**，首次打开会锚定手机时间，从第一天·春季开始；之后点「喂食(全体)」即可看羊跑来吃胡萝卜。

浏览器烧录需要电脑 Web Serial 支持；iPhone Safari 可用于互动，不用于 USB 烧录。也可下载 Release 中的一键包并按 [FLASHING.md](FLASHING.md) 用 Windows 双击 `一键烧录.bat` 烧录。

![羊圈屏幕画面示意：春季晴天，三只黑皮白毛羊与四季树](docs/images/screen-scene.png)

![手机网页控制台](docs/images/web-ui.png)

## 从源码编译

安装 Arduino CLI，使用下列已验证版本：

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.2.1
arduino-cli lib install "Adafruit GFX Library@1.13.0" "Adafruit ST7735 and ST7789 Library@1.12.0" "Adafruit BusIO@1.17.4"
python3 scripts/build.py
```

构建使用 `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi`。也可在 Arduino IDE 中打开 `sheep/sheep.ino`（主文件名必须与文件夹一致），选择 ESP32S3 Dev Module、16MB Flash、OPI PSRAM、USB CDC On Boot Disabled，上传速率设为 115200，然后编译上传。国内网络若 GitHub 拉取板卡包缓慢，可把索引换成 `https://arduino.me/packages/esp32.json` 镜像。

修改网页后必须重新编译并刷新手机网页才能加载新页面；更换 GPIO、屏幕驱动或尺寸时需自行适配 `config.h` 并重新编译。

## 测试与检查

```sh
python3 scripts/test.py
```

检查源码关键定义、8 针接线一致性、网页端点、文档与固件清单完整性。使用 `python3 scripts/flash.py --port COM3 --dry-run` 可只打印将要执行的烧录命令，不接触开发板。

## 常见问题

- **电脑找不到 COM 口：**优先确认 Type-C 线是「传数据版」而非「普通充电版」，并插板子标 `COM` 的接口；在设备管理器展开「端口 (COM 和 LPT)」，或用 `pnputil /enum-devices /connected` 生成插拔前后两份清单再 `fc` 对比，新增的 `USB 串行设备 (COMx)` / `USB-SERIAL CH340 (COMx)` 中的数字即端口号。
- **屏幕不亮或花屏：**先断电核对 8 根线与供电；若长杜邦线在 30 MHz 下花屏，把 `config.h` 的 `TFT_SPI_SPEED` 降到 `20000000` 或 `10000000` 后重烧。
- **有画面但手机搜不到热点：**断电 5 秒重插；仍不行时按住 BOOT 再上电，等待 2 秒后松开。若之前烧过别的 SoftAP 固件，工厂合并镜像会一并覆盖 NVS。
- **画面在棱镜下不够立体：**棱镜与屏幕约 45°，缓慢转动找虚像最亮最清晰的角度；环境光太强会冲淡虚像，建议在稍暗环境观看。绿色草地在棱镜下会呈现为一块悬浮草皮平台，四周贴黑胶布遮住屏幕发光边缘可增强悬浮感。
- **网页点了没反应：**手机必须连 `CyberSheep` 热点并打开 `http://192.168.4.1/`；更新固件后请下拉刷新网页，避免加载到旧缓存。
- **BOOT 键怎么用：**短按（<1.2 秒）给三只一起喂食；长按（≥1.2 秒）立即切换到当前季节的下一种天气，不用手机也可操纵。

更多实现细节见 [技术说明](sheep/README.md)，从买件到开玩的新手向图文指引见 [从买到玩](docs/从买到玩.html)。现有固件不实现 OTA、账号系统、云同步或精确测距。

## 开源许可

本项目原创部分采用 [MIT](LICENSE)。Adafruit 字体、Arduino-ESP32、ESP-IDF、ESP Web Tools 等依赖保留各自许可证，见 [第三方说明](THIRD_PARTY_NOTICES.md)。这是独立实现，不含其他创作者的原版源码或 UI 素材。
