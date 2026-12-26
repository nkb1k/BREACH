# 越界 · BREACH

**隙** 是一只住在 ESP32-S3 像素小屋里的桌宠。倾斜小屏，能看见床头和书桌的侧面。接上 USB，隙会从屏幕边的裂缝钻进 Mac，追一会儿鼠标，再把桌面上的图标变成收藏带回家。它听得懂离线中文口令，按昼夜作息，窗外的天气也能跟着你所在的城市变化。

<p align="center">
  <img src="docs/visit.gif" width="48%" alt="隙离开电脑桌，走到玻璃前画了一颗心">
  <img src="docs/bedtime.gif" width="48%" alt="隙跳上床，钻进被窝，睡醒后又爬了出来">
</p>

<p align="center">从桌前走到玻璃前画心　·　跳上床，钻进被窝睡一觉</p>

**版本 027**　[先看模拟](#先看模拟) · [小屋玩法](#小屋玩法) · [跨屏互动](#跨屏互动) · [完整口令表](docs/voice.md) · [固件安装](#固件安装) · [连接 Mac](#连接-mac) · [常见问题](#常见问题)

| 你手边有什么 | 可以体验什么 |
| --- | --- |
| 一台 Mac | 生成动图，打开可逐分钟查看的「隙的一天」，运行模拟测试 |
| 一台已刷入固件的小智 | 倾斜看景深、触摸互动、离线中文口令、家具和相处记忆 |
| 小智、Mac 和 USB 数据线 | 跨屏散步、桌面取物和取色、同步时间、感知忙闲。联网后还能同步天气 |

小屋以 160 × 120 像素绘制，在 320 × 240 屏幕上放大显示。角色、家具和动作由代码实时绘制，无需摄像头。本文动图和天气图由项目的模拟程序生成，使用与实机共用的绘图代码。

## 先看模拟

在 macOS 上准备好 Xcode 命令行工具、Python 3 和 FFmpeg。以下命令会生成一天的活动记录和画面，全程无需接开发板。

```sh
git clone https://github.com/nkb1k/BREACH.git breach-src
cd breach-src
bash BREACH/preview/agenda.sh
open "BREACH/releases/preview/隙的一天.html"
```

后续命令都从仓库根目录 `breach-src` 运行。想看连续动作，可以再生成两段动图。

```sh
bash BREACH/preview/living_reel.sh
bash BREACH/preview/desktop_reel.sh
open "BREACH/releases/preview"
```

## 小屋玩法

先把小智放到平时观看的角度，长按屏幕**顶边正中约 0.8 秒**校准视角。轻轻左右倾斜，观察墙面、地板和家具如何一起变化。再点点远处的空地，看隙走到房间深处。

| 操作 | 隙的反应 |
| --- | --- |
| 长按隙约 0.65 秒 | 放松下来，享受抚摸 |
| 连敲两下画面中下部的空白处 | 回应敲玻璃的动静 |
| 点床、灯、书桌或架上的摆件 | 去睡觉、开关灯、坐到桌前或取下收藏把玩 |
| 长按左侧窗内约 1.1 秒 | 单独打开或关闭麦克风 |
| 轻点左下角喇叭，或长按约 0.85 秒 | 轻点试听，长按切换音量。注意会切到最大音量，顺序为 2 档、5 档、静音 |

连上 Mac 后，菜单栏 **隙 → 小屋生活** 可以邀请它画心、藏宝、收拾小屋。展开 **隙的新生活**，还能让它喂鱼、浇花、换衣服、画画，或打开地板暗格。右侧位置会轮换用途。

**作息**　同步 Mac 时间后，隙会结合时段、精力、天气和你是否在电脑前决定下一件事。12:30 至 12:35 是午休时间，23:00 至次日 07:00 以睡觉为主。睡着时仍能叫醒它。自己活动时它会保持安静，叫名或抚摸时可以听到回应。

## 跨屏互动

点小智屏幕右侧的裂缝，或选 **隙 → 现在出门**。隙会跳到 Mac 的窗口边。桌宠浮窗允许点击穿透，可以继续操作下面的应用。轻点小智屏幕，或选 **叫它回家**，就能把它接回来。

![从左到右，隙在 Mac 上趴窗陪伴、躲猫猫、在桌角睡觉、挥手和展示收藏](docs/desktop.gif)

在 **隙 → 桌面生活** 里可以点名邀请上图的五种活动。从左到右依次是趴窗陪伴、躲猫猫、桌角打盹、过来挥手和展示收藏。挥手需要打开「追逐鼠标」，展示收藏需要架上已有摆件。

还有三种跨屏游戏可以试试。

- **跨屏追球**　把小屋地上的球往右拖，隙会跟着球跑上 Mac。
- **搬一个大箱子**　箱子卡在小屏边缘时，按住小智屏幕右侧帮它拉一把。
- **留下脚印和涂鸦**　隙在桌面走过的地方会留下短暂的痕迹，过一会儿自行消失。

### 桌面上的东西怎么变成家具

第一次进屋时，摆设可能比动图少。选 **隙 → 带件东西回来**，它会从桌面顶层挑一个图标，带回一件像素摆件。收藏架显示最近四件，家具按位置单独保存。同一位置可以换款，旧摆件离架后，家具仍能留下。

| 桌面项目 | 收藏架 | 小屋里的变化 |
| --- | --- | --- |
| 图片 | 袖珍相框 | 台灯 |
| 视频 | 场记板 | 沙发 |
| 文件夹 | 档案盒 | 抽屉柜 |
| 文档 | 小书 | 床 |
| 压缩包、磁盘映像 | 蝴蝶结包裹 | 收纳箱 |
| 应用、脚本、部分源文件 | 游戏手柄 | 电脑桌 |
| 音频 | 黑胶唱片 | 唱机柜 |
| 其他类型 | 星光瓶 | 夜灯 |

打开 **散步时从壁纸和图标取色**，隙会逐渐偏爱常见的颜色，小屋配色也会跟着变。想看它抱着已有的玩具出门，可以选「带收藏来给我看」，回来时仍是原来那件。

## 中文语音

先叫 **「小隙」** 或 **「隙隙」**，等它回应完，在约 **8 秒** 内说一条口令。下一条需要重新叫名。语音在小智本机离线识别，支持 [5 种叫名和 138 种操作说法](docs/voice.md)。

| 想做什么 | 可以这样说 |
| --- | --- |
| 打招呼、陪它玩 | 「你在干嘛」「过来贴贴」「陪我玩球」 |
| 专心工作、回来陪它 | 「我要工作了」暂停自动出门 30 分钟，「我回来了」提前结束 |
| 控制小智音量 | 「小声一点」「恢复正常音量」「静音」「取消静音」 |
| 控制小智背光 | 「屏幕暗一点」「屏幕太暗了」「把亮度调到最高」 |
| 休息或锁屏 | 「晚安」让隙上床，「锁屏」关闭背光、扬声器和麦克风 |

**锁屏后只能按实体 B 键（BOOT / GPIO0）唤醒。** 先松开，再单独按一次 B 键。触摸和叫名都无法解锁，重启后仍保留锁屏状态。音量、亮度和锁屏只作用于小智。

## 天气与隐私

![同一间小屋的晴天、多云、阴天、雾天、雨天、雪天、雷雨和夜间亮度反馈](docs/weather.png)

在 **隙 → 小屋生活 → 窗外 · 实时天气** 开启天气同步。上排依次为晴、多云、阴、雾，下排为雨、雪、雷雨和夜间亮度反馈。

- **天气**　Mac 将经纬度四舍五入到 0.1 度后查询 [Open-Meteo](https://open-meteo.com/)，成功后约 15 分钟刷新一次。小智仅接收天气、昼夜和有效期等状态。选手动晴天或雨天可暂停查询。
- **桌面**　客户端利用窗口位置、鼠标位置和系统空闲时长安排动作。取物时读取桌面顶层项目的名称、类型和可用布局，取色时使用壁纸和图标缩略图。原文件留在原处。可分别关闭追逐鼠标、自动收集、取色、忙闲感知和自动出门。
- **语音与存档**　小智不保存录音，也不向 Mac 传输音频。收藏、相处记忆和设置保存在设备上。Mac 另有收藏架缓存，空架连接时可能恢复缓存中的摆件。

<details>
<summary>可选配置 · 定位不可用时使用固定城市</summary>

在构建 Mac 应用前创建 `BREACH/mac/WeatherFallback.local.plist`，根字典包含 `Name`（城市名，字符串）、`Latitude`（纬度，实数）和 `Longitude`（经度，实数）。修改后重新构建客户端。

没有定位且未配置城市时，不会发送坐标请求。如果配置了备用城市，关闭「跟随 Mac 定位」后仍会查询该城市。要停止查询，选择手动天气。

</details>

## 固件安装

本版适配 **立创开发板 Dev S3**，使用 ESP32-S3、16 MB Flash、八线 PSRAM、320 × 240 触摸屏、QMI8658、ES7210 和 ES8311。其他板卡需先核对并适配引脚、显示、触摸、音频和电源控制。

### 构建

安装 ESP-IDF 5.5.4，按实际路径修改第一行。构建脚本只编译，不会写入设备。

```sh
source /path/to/esp-idf/export.sh
bash BREACH/firmware/build-local.sh
python3 -m serial.tools.list_ports -v
```

首次构建会按[依赖声明](BREACH/firmware/main/idf_component.yml)和[锁文件](BREACH/firmware/dependencies.lock)下载组件。已有相同版本的离线组件时，可用 `MANAGED=/path/to/managed_components bash BREACH/firmware/build-local.sh`。产物位于 `BREACH/firmware/build/`，包括应用 `breach.bin` 和语音模型 `srmodels/srmodels.bin`。

### 选择一种刷写方式

**刷写前先退出「越界」和串口监视器，核对板型、USB 序列号及[分区表](BREACH/firmware/partitions.csv)，完整备份并校验原 Flash。** 将下方示例端口替换为刚才查到的设备路径。备份可能含有个人数据，请保存在本地。

**首次安装或更换分区布局**　确认可以覆盖原固件后，按构建生成的 `flash_args` 写入引导程序、分区表、应用和语音模型。

```sh
PORT=/dev/cu.usbmodemXXXX
idf.py -C BREACH/firmware -p "$PORT" flash
```

**已有兼容版本升级**　仅当引导程序、分区布局和语音模型都与当前构建兼容时，才可只更新 `0x10000` 的应用区。切勿把原厂设备直接当作兼容版本。

```sh
PORT=/dev/cu.usbmodemXXXX
idf.py -C BREACH/firmware -p "$PORT" app-flash
```

收藏和设置存放在 NVS。整片擦除会清掉它们。完成后先确认小屋能正常显示、触摸和随倾斜变化，再连接 Mac 客户端。

## 连接 Mac

1. 用 USB **数据线**连接小智。在「系统信息 → USB」中查看序列号，也可以用 `python3 -m serial.tools.list_ports -v` 查询，后者需要 pyserial。
2. 把示例序列号换成自己的。客户端只匹配指定序列号的 `/dev/cu.usbmodem*` 设备，未配置时保持断开。

   ```sh
   printf '%s\n' 'AA:BB:CC:DD:EE:FF' > BREACH/mac/BoardSerial.local
   bash BREACH/mac/build.sh
   BREACH/mac/越界.app/Contents/MacOS/Breach --port
   ```

3. `--port` 只查找匹配端口。确认打印出目标路径后，运行 `open BREACH/mac/越界.app`。在菜单栏找到 **隙**，等状态变成「在小屋里」，选「现在出门」，再轻点小智把它接回家。

也可用 `defaults write local.breach.crossing BoardSerial -string 'AA:BB:CC:DD:EE:FF'` 设置本机覆盖值，重启客户端生效。该值优先于构建时配置。本地序列号和备用城市可能打包进个人构建的应用，请勿直接公开分享该应用、设备备份或日志。

## 常见问题

| 现象 | 先检查什么 |
| --- | --- |
| 一直显示「等待设备」 | 核对数据线、序列号和 `--port` 输出。关闭占用串口的监视器。若曾设置本机覆盖值，检查 `defaults read local.breach.crossing BoardSerial`。 |
| 叫名字有回应，后面的指令没生效 | 将名字和操作分成两句。「小隙过来」整句算叫名，等回应后再说「过来贴贴」。 |
| 说话没反应 | 先排除锁屏、静音和关闭收音，再用「小隙」试一次。需要语音控制时请确认首次刷写包含语音模型。 |
| 桌面动作是灰色的 | 确认两端均为 027、小智已解锁且隙已回家。检查追逐鼠标开关和收藏架是否有摆件。 |
| 想查看设备运行状态 | 先退出「越界」，再用 `python3 BREACH/firmware/monitor.py "$PORT" "$SERIAL"`。两个变量分别填实际端口和 USB 序列号。 |

## 开发与测试

在 macOS 上运行 `bash BREACH/preview/check.sh`。测试启用 AddressSanitizer 和 UndefinedBehaviorSanitizer，覆盖家具落地、触摸、作息、跨屏往返、口令分发、收音异常、锁屏和存档恢复。实际拾音效果、屏幕观感和按键手感需在目标硬件上确认。

| 想研究的部分 | 源码入口 |
| --- | --- |
| 小屋绘制与空间投影 | [breach.cpp](BREACH/firmware/main/breach.cpp) · [floor_view.h](BREACH/firmware/main/floor_view.h) |
| 自主活动、作息与记忆 | [life.cpp](BREACH/firmware/main/life.cpp) · [home.h](BREACH/firmware/main/home.h) · [memory.h](BREACH/firmware/main/memory.h) |
| 语音、触摸与硬件 | [controls.h](BREACH/firmware/main/controls.h) · [listener.cpp](BREACH/firmware/main/listener.cpp) · [main.cpp](BREACH/firmware/main/main.cpp) |
| 跨屏协议与桌面行为 | [crossing.cpp](BREACH/firmware/main/crossing.cpp) · [main.mm](BREACH/mac/main.mm) · [walk.h](BREACH/mac/walk.h) |
| 取物、配色与天气 | [treasures.h](BREACH/mac/treasures.h) · [palette.h](BREACH/mac/palette.h) · [weather.h](BREACH/mac/weather.h) |
| 模拟与回归 | [preview](BREACH/preview) · [check.sh](BREACH/preview/check.sh) |
