# Linux 开发环境搭建指南

本文档描述如何在 Ubuntu 上搭建 AudioPlayer 项目的开发环境。

## 系统要求

- Linux x64。当前开发 CI 使用 Ubuntu 26.04
- 至少 4GB 内存
- 10GB 可用磁盘空间
- 验证实际音频输出时需要声卡或 USB DAC

> **WSL 用户**: 请参阅 [WSL 设置指南](wsl-setup.md) 了解 WSL2 特有的配置步骤和限制。

## 依赖安装

### 基础构建工具

```bash
sudo apt update
sudo apt install -y build-essential cmake git pkg-config
```

### Qt6 开发库

```bash
sudo apt install -y \
    qt6-base-dev \
    qt6-multimedia-dev
```

CMake 要求 Qt 6.5 或更高版本。Ubuntu 24.04 的系统 Qt 低于这个要求，可按 [Qt SDK 安装步骤](wsl-setup.md#安装依赖和-qt) 使用 `versions/qt.txt` 中的版本，并通过 `CMAKE_PREFIX_PATH` 指定 SDK 根目录。

### ALSA 开发库

```bash
sudo apt install -y libasound2-dev
```

### 自编译 FFmpeg 音频核心

```bash
sudo apt install -y nasm curl xz-utils
```

应用构建需要仓库锁定版本的 `ffmpeg`、`ffprobe` 和 libav 静态库。克隆后使用下面的构建脚本生成它们。

### 可选：PulseAudio 开发库

如果需要测试默认设备（通过 PulseAudio）：

```bash
sudo apt install -y libpulse-dev
```

### 一键安装所有依赖

```bash
sudo apt update && sudo apt install -y \
    build-essential cmake git pkg-config \
    qt6-base-dev qt6-multimedia-dev \
    libasound2-dev nasm curl xz-utils
```

## 获取代码

```bash
git clone https://github.com/TiercelX/AudioPlayer.git
cd AudioPlayer
```

## 构建

```bash
bash scripts/build-ffmpeg-audio-core-linux.sh
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Debug \
    -DAUDIOPLAYER_FFMPEG_AUDIO_CORE_ROOT="$PWD/build-linux/ffmpeg-audio-core" \
    -DAUDIOPLAYER_REQUIRE_FFMPEG_AUDIO_CORE=ON \
    -DAUDIOPLAYER_REQUIRE_LIBAV_DECODER=ON
cmake --build build-linux --parallel "$(nproc)"
QT_QPA_PLATFORM=offscreen ctest --test-dir build-linux --output-on-failure --no-tests=error
```

## 运行

```bash
AUDIOPLAYER_FFMPEG_PATH="$PWD/build-linux/ffmpeg-audio-core/bin/ffmpeg" \
AUDIOPLAYER_FFPROBE_PATH="$PWD/build-linux/ffmpeg-audio-core/bin/ffprobe" \
    ./build-linux/AudioPlayer
```

## 终端播放器

安装或解压 Linux 测试包后运行：

```bash
./bin/AudioPlayer --cli
./bin/AudioPlayer --cli "/path/to/album track.flac"
```

终端里输入 `open /path/to/album track.flac` 可打开并播放文件。
`pause` 暂停，`play` 恢复，`seek 90` 跳到第 90 秒，`volume 35` 设置音量，
`status` 查看进度，`stop` 停止，`quit` 退出。使用源码构建时，保留上文的
两个工具路径设置，把启动命令改为 `./build-linux/AudioPlayer --cli`。

在脚本中可给出文件参数并把标准输入重定向到 `/dev/null`。
程序播放完成后退出，打开或播放失败时返回非零退出码。

## 安装和桌面打开

解压 Ubuntu 测试包后，可从解压目录打开本地音频：

```bash
./bin/AudioPlayer "/path/to/sample.flac"
```

从源码安装可执行 `cmake --install build-linux --prefix /path/to/prefix`。
安装会把仓库自编译的工具放在 `bin/audioplayer-tools/`，并在
`share/applications/` 提供 AudioPlayer 的桌面条目。桌面会话需要能从
`PATH` 找到该前缀下的 `AudioPlayer`，且前缀的 `share` 目录应在
`XDG_DATA_DIRS` 中。直接运行解压包中的程序时可继续使用上面的命令。
安装版把缓存和日志默认写入 `${XDG_CACHE_HOME:-$HOME/.cache}/AudioPlayer`，
便于从只读安装目录启动。源码构建目录仍保留自己的 `cache/`。

## 无声卡播放烟测

```bash
python3 scripts/test-linux-playback.py build-linux/AudioPlayer \
    build-linux/ffmpeg-audio-core build-linux/linux-playback-smoke
```

脚本生成短 WAV、24 位 WAV 和损坏文件，并用进程独立的 ALSA 配置检查
PCM、自然结束及设备或解码错误。日志与报告写在输出目录中。实际声卡
验证使用下列设备检查。

## 验证 ALSA 设备

桌面「播放 → 输出设备」菜单显示原生 ALSA 的 `hw:` 和 `plughw:` 设备。
选择「默认输出设备」时，共享播放使用 `default`。开启「独占模式」后
会尝试直接使用硬件 PCM，默认目标为 `hw:0`。播放器先尝试源格式，再尝试
同设备能够配置的 PCM 格式。打开或格式协商失败时回退到 `plughw:`，再尝试
`default`。「精确播放」默认开启，兼容协商时优先保留源声道数。
播放期间「媒体信息」会显示实际打开的设备、输出模式和格式。

脚本可以先导出清单，再按同一份清单的序号选择设备：

```bash
QT_QPA_PLATFORM=offscreen ./build-linux/AudioPlayer --output-devices-json devices.json
./build-linux/AudioPlayer --output-device-index 0 --exclusive-mode sample.wav
```

序号从 0 开始，`-1` 代表默认设备。清单的 `alsa` 数组包含设备序号、
十六进制设备 ID、描述和 PCM 类型，格式探测不可用时 `format` 为 `null`。

### 查看声卡信息

```bash
cat /proc/asound/cards
```

### 查看播放设备

```bash
aplay -l
```

### 查看录音设备

```bash
arecord -l
```

### 测试 ALSA 输出

```bash
# 播放测试音
speaker-test -t sine -f 440 -l 1

# 播放音频文件
aplay /usr/share/sounds/alsa/Front_Center.wav
```

### 查看设备支持的格式

```bash
# 查看 hw:0 设备的详细信息
cat /proc/asound/card0/pcm0p/sub0/hw_params

# 查看设备能力
cat /proc/asound/card0/pcm0p/sub0/info
```

## 权限配置

### 将用户添加到 audio 组

```bash
sudo usermod -aG audio $USER
```

注销并重新登录以使组更改生效。

### 验证权限

```bash
groups | grep audio
```

## 常见问题

### Qt6 找不到

```
CMake Error: Could not find a package configuration file provided by "Qt6"
```

解决方案：

```bash
# 查找 Qt6 安装路径
find /usr -name "Qt6Config.cmake" 2>/dev/null

# 设置环境变量
export CMAKE_PREFIX_PATH=/usr/lib/qt6

# 或在 cmake 命令中指定
cmake -S . -B build-linux -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
```

### ALSA 找不到

```
Package alsa was not found
```

解决方案：

```bash
# 验证 pkg-config 能找到 alsa
pkg-config --cflags --libs alsa

# 如果找不到，检查安装
dpkg -l | grep libasound2-dev
```

### 权限被拒绝

```
ALSA lib pcm.c:856:(snd_pcm_open_noupdate) Unknown PCM cards.pcm.front
```

解决方案：

```bash
# 确保用户在 audio 组
sudo usermod -aG audio $USER

# 重新登录后验证
groups
```

### 声卡未检测到

```bash
# 检查内核模块
lsmod | grep snd

# 重新加载声卡驱动
sudo alsa force-reload
```

## 开发工具推荐

### IDE

- **VS Code** + C/C++ 扩展 + CMake Tools
- **Qt Creator**（如果安装了完整 Qt SDK）
- **CLion**

### 调试工具

```bash
# 安装调试工具
sudo apt install -y gdb valgrind

# 使用 gdb 调试
gdb ./AudioPlayer

# 使用 valgrind 检查内存
valgrind --leak-check=full ./AudioPlayer
```

### ALSA 调试工具

```bash
# 安装 ALSA 工具
sudo apt install -y alsa-utils

# 查看 ALSA 信息
alsa-info.sh

# 监控 ALSA 事件
alsactl monitor
```

## 环境验证清单

- [ ] `cmake --version` 显示 3.19 或更高
- [ ] `pkg-config --modversion Qt6Core` 显示 6.5 或更高
- [ ] `pkg-config --cflags --libs alsa` 正常输出
- [ ] `build-linux/ffmpeg-audio-core/bin/ffmpeg -version` 和 `ffprobe -version`（同目录）与 `versions/ffmpeg.txt` 一致
- [ ] `aplay -l` 能看到音频设备
- [ ] CMake 配置成功并报告 `Using self-built FFmpeg audio-core runtime`
- [ ] 构建和 `AudioPlayerTests` 通过
- [ ] `./build-linux/AudioPlayer` 能启动并显示界面
