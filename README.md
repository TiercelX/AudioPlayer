# AudioPlayer

AudioPlayer 是一个 Qt 6 / C++ 桌面音频播放器。这个仓库的开发与发布验证覆盖 Windows 和 Linux，主要原生输出后端为 Windows WASAPI、Windows ASIO 和 Linux ALSA。

## 开始开发

开发构建和 CI 要求自编译的 FFmpeg 音频核心，包含 `ffmpeg`、`ffprobe` 和供播放器静态链接的 libav。版本以 [versions/ffmpeg.txt](versions/ffmpeg.txt) 为准。CMake 最低要求 3.19，Qt 最低要求 6.5，CI 的 Qt SDK 版本见 [versions/qt.txt](versions/qt.txt)。

- Windows 使用 Visual Studio 2026 x64、Qt MSVC x64 和 MSYS2。按 [FFmpeg 音频核心构建示例](FFMPEG_AUDIO_CORE.md#build-examples) 生成依赖，再用 [PowerShell 验证流程](docs/dev/harness.md) 构建、运行单测和检查报告。
- Linux 的依赖安装、Debug 构建、单测和启动命令见 [Linux 开发指南](docs/dev/linux-dev-setup.md)。使用 WSL2 时见 [WSL 开发指南](docs/dev/wsl-setup.md)。

Linux 可以用 `./bin/AudioPlayer --cli` 启动[终端播放器](docs/dev/linux-dev-setup.md#终端播放器)。

## 项目状态

- [验证与打包状态](docs/bug/harness-report-status.md) 记录已验证的版本、运行链接和设备测试边界。[Release test packages](.github/workflows/release-packages.yml) 生成 Windows 与 Ubuntu x64 测试包。
- [问题与状态索引](docs/bug/README.md) 可按后端或主题查找当前调查和下一步。读代码从 [代码导航](docs/dev/code-map.md) 开始。
