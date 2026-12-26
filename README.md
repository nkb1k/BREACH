# 越界 · BREACH

**隙** 住在 ESP32-S3 的像素小屋里。倾斜设备可以看见家具的侧面。点亮屏幕右侧的裂缝，它会钻进 Mac，在你的窗口边趴一会儿，再带着新收藏回家。

![隙在 Mac 上趴窗、躲猫猫、睡觉、挥手和展示收藏的模拟动画](docs/desktop.gif)

## 可以怎么玩

- **小屋**　隙会在景深方向走动，使用电脑桌、唱片机和台灯，给花浇水、喂鱼、藏东西、画画、换装。右侧家具轮换出现。长按身体可以安抚它，点空枕头可以哄睡。
- **跨屏**　通过 USB 数据线连接 Mac。在菜单栏「隙」里选择「桌面生活」，可以邀它追球、搬箱子或留下会消失的脚印和涂鸦。轻点小智屏幕即可召回。
- **收藏**　「带件东西回来」从桌面图标中挑选像素摆件，最多保留最近四件。对应家具和喜好独立保存。「带收藏来给我看」会带着旧玩具出门并原样带回。
- **作息**　Mac 同步本地时间。23 点到次日 7 点以睡觉为主，午间会打个盹。也会根据精力、天气、相处经历和 Mac 忙闲调整活动。
- **语音**　先叫「小隙」或「隙隙」，等回应结束后，在 8 秒内说一条口令。例如「过来贴贴」「我回来了」「屏幕暗一点」或「锁屏」。使用本地普通话词表，支持 5 种叫名与 138 种操作说法。音量和亮度只影响小智。

![同一房间的晴天、多云、阴天、雾天、雨天、雪天、雷雨和夜间亮度反馈](docs/weather.png)

以上为程序生成的模拟图。动画由固件和 Mac 共享的 C++ 绘图代码实时生成，不依赖录制的视频或摄像头。

## 先在 Mac 上运行模拟

安装 Xcode 命令行工具。完整回归需要 macOS 的 AppKit 和 CoreLocation。生成动画另需 FFmpeg，生成日程图还需要 Python 3。

```sh
cd BREACH
bash preview/check.sh
bash preview/agenda.sh
bash preview/living_reel.sh
bash preview/desktop_reel.sh
```

回归测试启用 AddressSanitizer 和 UndefinedBehaviorSanitizer，覆盖互动、作息、跨屏、语音指令分发、收音异常和存档。预览输出在 `BREACH/releases/preview/`，打开其中的 `隙的一天.html` 可逐分钟查看模拟生活。以上命令不要求接上开发板。

## 构建 027 固件

适配立创开发板 Dev S3，使用 ESP32-S3、16 MB Flash、八线 PSRAM、320 × 240 触摸屏、QMI8658、ES7210 和 ES8311。其他板卡需先适配引脚、显示和电源控制。

在已安装 ESP-IDF 5.5.4 的环境中，从仓库根目录运行以下命令。将第一行改成自己的 ESP-IDF 路径。

```sh
source /path/to/esp-idf/export.sh
cd BREACH
bash firmware/build-local.sh
```

首次构建由 ESP-IDF Component Manager 根据 [依赖声明](BREACH/firmware/main/idf_component.yml) 和 [锁文件](BREACH/firmware/dependencies.lock) 获取组件。已有相同版本的离线组件目录时，可用 `MANAGED=/path/to/managed_components bash firmware/build-local.sh`。固件和中文语音模型将分别生成在 `firmware/build/breach.bin` 和 `firmware/build/srmodels/srmodels.bin`。

**刷写前请先备份原设备并核对型号与[分区表](BREACH/firmware/partitions.csv)。** 本项目使用独立分区布局。`breach.bin` 只含应用，原厂固件不能假定兼容。构建脚本不刷写设备。已有存档在 NVS，整片擦除会丢失收藏、相处记忆和设置。

## 配对 Mac 客户端

用数据线连接板子，运行 `python3 -m serial.tools.list_ports -v` 查看对应端口的 USB 序列号。该命令需要 pyserial，也可以在 macOS 系统信息的 USB 栏查看。请核对设备身份，避免选错串口。

从仓库根目录执行以下命令，将示例替换成自己的序列号。

```sh
cd BREACH
printf '%s\n' 'AA:BB:CC:DD:EE:FF' > mac/BoardSerial.local
bash mac/build.sh
open mac/越界.app
```

客户端只打开序列号精确匹配的设备。也可用 `defaults write local.breach.crossing BoardSerial -string 'AA:BB:CC:DD:EE:FF'` 设置本机覆盖值，重新启动客户端生效。无配置时保持断开。需要用其他工具读串口时，先在菜单栏退出「越界」。

**睡觉和锁屏的区别**　睡觉时画面仍在，触摸或叫名字可以互动。锁屏会关闭背光、麦克风和扬声器，只有实体 B 键（BOOT / IO0）能解锁。长按窗内约 1.1 秒可单独开关收音。

## 天气和隐私

- 实时天气使用 [Open-Meteo](https://open-meteo.com/)。若授权定位，Mac 按 0.1 度取整后查询天气。小智只接收天气、昼夜和有效期等状态。菜单支持手动晴雨。
- 如需未定位时使用固定城市，可在构建前创建 `BREACH/mac/WeatherFallback.local.plist`，根字典中提供 `Name` 字符串、`Latitude` 和 `Longitude` 两个数值。未配置且无定位时不会发送坐标请求。
- Mac 主要使用窗口位置、鼠标位置和系统空闲时间。桌面取物读取顶层项目名称、类型、图标与可用布局。取色使用壁纸和图标缩略图。可分别关闭鼠标追逐、自动收集、取色、忙闲感知和自动出门。不会改动桌面原文件。
- 语音在小智上处理，不保存录音、不向 Mac 上传音频。设备序列号、备用城市、运行日志和私人存档不属于源码。个人构建的应用包可能包含本地配置，请勿直接公开上传。

## 代码入口

| 目录 | 内容 |
| --- | --- |
| [firmware/main](BREACH/firmware/main) | 房间渲染、行为、传感器、语音、存档和 USB 协议 |
| [mac](BREACH/mac) | 菜单栏应用、窗口动作、桌面取物、天气和串口 |
| [preview](BREACH/preview) | 模拟、测试和参考图生成脚本 |
