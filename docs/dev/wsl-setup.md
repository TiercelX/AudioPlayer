# WSL2 Ubuntu 开发环境

在启用了 WSLg 的 Windows 11 上，用 WSL2 Ubuntu 构建和运行 Linux 版 AudioPlayer。以下命令从仓库根目录执行。首次使用时可将仓库克隆到 WSL 的 Linux 文件系统，以减少跨文件系统编译的开销。

## 安装依赖和 Qt

```bash
sudo apt update
sudo apt install -y build-essential cmake git pkg-config nasm ninja-build curl xz-utils \
    libasound2-dev libgl-dev libpulse0 libxcb-cursor0 libva2 libva-drm2 libva-x11-2 \
    alsa-utils pipx
```

Ubuntu 24.04 的系统 Qt 低于 CMake 要求的 Qt 6.5。通过 `aqtinstall` 安装仓库为 CI 锁定的 Qt SDK 和 Qt Multimedia：

```bash
pipx install aqtinstall
qt_version=$(tr -d '\r\n' < versions/qt.txt)
"$HOME/.local/bin/aqt" install-qt linux desktop "$qt_version" linux_gcc_64 \
    -m qtmultimedia -O "$HOME/Qt"
qt_prefix="$HOME/Qt/$qt_version/gcc_64"
```

## 构建与测试

```bash
JOBS=2 bash scripts/build-ffmpeg-audio-core-linux.sh
audio_core="$PWD/build-linux/ffmpeg-audio-core"
cmake -S . -B build-linux -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_PREFIX_PATH="$qt_prefix" \
    -DAUDIOPLAYER_FFMPEG_AUDIO_CORE_ROOT="$audio_core" \
    -DAUDIOPLAYER_REQUIRE_FFMPEG_AUDIO_CORE=ON \
    -DAUDIOPLAYER_REQUIRE_LIBAV_DECODER=ON
cmake --build build-linux --parallel 2 --target AudioPlayer AudioPlayerTests
QT_QPA_PLATFORM=offscreen ctest --test-dir build-linux --output-on-failure \
    --no-tests=error -R '^AudioPlayerTests$'
```

FFmpeg 脚本按 `versions/ffmpeg.txt` 构建。检查 CMake 输出中的 `Using self-built FFmpeg audio-core runtime`，并用 `"$audio_core/bin/ffmpeg" -version` 和 `"$audio_core/bin/ffprobe" -version` 查看工具版本。若原目录使用了其他 CMake 生成器，给 `-B` 传一个新的目录，并用同一目录执行构建、CTest 和启动。

## 运行

```bash
AUDIOPLAYER_FFMPEG_PATH="$audio_core/bin/ffmpeg" \
AUDIOPLAYER_FFPROBE_PATH="$audio_core/bin/ffprobe" \
    ./build-linux/AudioPlayer
```

WSLg 可用于检查界面和环境提供的基本播放。实际声卡的 ALSA `hw:` 独占、输出格式、热插拔以及 XRUN 恢复需要在有对应设备的 Linux 环境验证。设备侧测试命令见 [Linux 开发指南](linux-dev-setup.md)。
