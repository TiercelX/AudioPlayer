# Linux ALSA 后端状态

本文件跟踪 Linux ALSA 音频后端的开发进度和已知问题。

## 桌面输出控制与设备清单

- 桌面输出菜单、`--output-device-index` 和 `--output-devices-json` 共用
  原生 ALSA 枚举。独占开关接入 ALSA，精确播放在独占模式下可用。
  暂停时更改设备或模式会释放旧管线，恢复时按当前位置打开新配置。
- `scripts/test-linux-playback.py` 通过虚拟 `hw:Virtual` 检查 JSON
  设备索引、按索引启动独占路径和自然结束。真实声卡独占及热插拔仍待实测。

## 独占格式协商与回退

- ALSA 先尝试源 PCM，再实际配置同设备的兼容候选。直接 PCM 无法打开或
  不接受候选时，尝试 `plughw:` 和 `default`。媒体信息显示实际输出模式。
- `scripts/test-linux-playback.py` 用虚拟 ALSA 验证同设备的整型到浮点
  回退，以及直接 PCM 能打开但拒绝所有候选时转到兼容输出。

## 当前验证：2026-11-29（Linux 终端播放器）

- `AudioPlayer --cli [source]` 通过 Qt Core 启动 Linux ALSA 和内置 libav。
  终端可打开文件、暂停、恢复、跳转、调音量、查看进度、停止和退出。
- PASS：strict Debug 构建和 `AudioPlayerTests`。在未设置 `DISPLAY`、
  `WAYLAND_DISPLAY` 或 `QT_QPA_PLATFORM` 的环境，通过虚拟 PCM 验证
  伪终端交互与文件名空格处理。不存在的文件返回退出码 1。
  交互记录：`/workspace/scratch/audio-cli/interactive.log`。
- PASS：`scripts/test-linux-playback.py` 的五个用例，包括无图形服务时
  终端播放短文件、完整输出 PCM 并自动退出。证据：
  `/workspace/scratch/audio-cli-ci/run-ov9qi212/`。实际声卡结果仍为 INCONCLUSIVE。
- PASS：Ubuntu Release 在 `4012406` 构建并上传，包内 `--cli --help`
  通过无显示服务检查。本地安装版也在未设置工具覆盖时调用包内 FFprobe 并播放完整短 WAV。
  [Ubuntu Release 验证](https://github.com/TiercelX/AudioPlayer/actions/runs/46253429718/job/141316613159)。

## 当前验证：2026-11-29（跳转与输出刷新）

- ALSA 进度使用源文件时间轴。跳转和重建之后保留起点，并从已写入帧中扣除 ALSA 报告的排队延迟。
  暂停时跳转会停留在暂停状态，恢复时才打开输出。过期输出事件和延迟恢复任务按缓冲代次过滤。
- PASS：自编译 FFmpeg 9.1 的 Debug 构建与 `AudioPlayerTests`。
  PASS（虚拟 PCM）：播放中两次刷新从 29866、55479 ms 恢复，报告记录两次输出完成。
  播放中和暂停后跳转均从 120000 ms 开始，暂停用例在收到恢复命令前保持暂停。
  日志与报告位于 `/workspace/scratch/audio-linux-alsa/timeline-{refresh,paused,playing}.*`。
  端点输出和实际声卡切换仍为 INCONCLUSIVE。

## 当前验证：2026-11-29（短文件与自然结束）

- 修复 ALSA 将启动缓冲门槛持续用于播放尾部的问题。输出按完整帧读取，处理短写，并在解码 EOF 后排空 PCM；
  标记自然结束的信号绑定播放会话和缓冲代次。停止、换源和重建先释放输出，再停止解码并关闭 PCM。
- PASS：`cmake --build /workspace/scratch/audio-strict-build --parallel 3 --target AudioPlayer AudioPlayerTests`
  与同构建目录的 `QT_QPA_PLATFORM=offscreen ctest --output-on-failure --no-tests=error -R '^AudioPlayerTests$'`。
- PASS（虚拟 PCM）：50 ms WAV 在修复前写出 0 字节，修复后写出完整 9600 字节。
  24 位 WAV 的完整 288000 字节也与源 PCM 一致。两个用例都记录一次自然结束。
  证据位于 `/workspace/scratch/audio-linux-alsa/{short-before,short-after,packed-after}.json` 及同目录 RAW 文件。
- PASS（应用操作）：`control-after.json` 记录暂停、恢复、跳转和停止；`invalid-after.json` 对损坏 WAV
  显示文件无法解码并停止。虚拟输出端点判定仍为 INCONCLUSIVE。
- 输出刷新能够重建管线，但 `refresh-after.json` 仍判为 FAIL。刷新返回 0 ms，且 ALSA 的日志未满足报告中的切换完成判据。

## 当前验证：2026-11-29（原生 ALSA 输出）

- Linux 直接使用选中的 ALSA PCM（默认 `default`，独占默认 `hw:0`）协商输出。Qt Multimedia 未枚举设备时，仍能尝试原生 PCM。
- 设备打开失败时显示设备名、ALSA 错误和排查方向。协商使用同一组格式、采样率和声道约束，应用参数失败时停止启动。
- PASS：自编译 FFmpeg 9.1 / libav 的 Debug 构建和 `AudioPlayerTests`。
  命令：`cmake --build /workspace/scratch/audio-strict-build --parallel 3 --target AudioPlayer AudioPlayerTests`，
  `QT_QPA_PLATFORM=offscreen ctest --test-dir /workspace/scratch/audio-strict-build --output-on-failure --no-tests=error -R '^AudioPlayerTests$'`。
- PASS（虚拟 PCM）：用 `ALSA_CONFIG_PATH=/workspace/scratch/audio-linux-alsa/virtual.conf` 和离屏播放器，
  打开带空格文件名的 WAV，完成暂停、恢复、跳转至 12000 ms 和停止。输出了 16 位 PCM。
  报告：`/workspace/scratch/audio-linux-alsa/control.json`。
  同目录的 `short24.json` 对应 24 位打包输出，开头 1200 字节与源 PCM 一致。
- PASS（预期失败检查）：`unavailable.conf` 模拟设备不可用，应用记录 `DeviceNotFound` 和 `default`
  设备错误，未开始播放。报告：`/workspace/scratch/audio-linux-alsa/unavailable.json`。
- INCONCLUSIVE：真实声卡、独占模式、设备切换和扬声器输出。云端无物理声卡，虚拟 PCM
  只验证应用到 ALSA 插件的数据路径。原应用报告的端点判定保持 INCONCLUSIVE。

## 当前验证基线

- Linux Debug 使用自编译 FFmpeg 9.1 和内置 libav。构建、CTest、虚拟 PCM
  烟测和桌面文件启动已在云端通过。
- 虚拟 PCM 烟测命令见 [Linux 开发指南](../dev/linux-dev-setup.md#无声卡播放烟测)。
  它验证软件输出和错误报告。声卡端的采样率、位深和连续性仍待实测。

## 当前焦点

1. 在带音频设备的 Linux 上确认系统默认输出和常用格式。
2. 实测 `hw:` 独占采样率、位深与不兼容格式的降级。
3. 实测设备切换、热插拔和错误恢复，保留设备日志及播放位置证据。

## 当前验收标准

- 能在 Ubuntu 上编译运行
- 能播放常见音频格式（MP3, FLAC, WAV）
- 独占模式下能精确输出 16/24/32 位深
- 独占模式下能精确输出目标采样率
- 格式不支持时能优雅降级

## 文件清单

| 文件 | 状态 | 说明 |
|------|------|------|
| `src/backends/alsa/linuxalsaaudioplayer.h` | ✅ 已创建 | 主类声明 |
| `src/backends/alsa/linuxalsaaudioplayer.cpp` | ✅ 已创建 | 播放控制 |
| `src/backends/alsa/linuxalsaaudioplayer_output.cpp` | ✅ 已创建 | 设备枚举、格式协商 |
| `src/backends/alsa/linuxalsaaudioplayer_state.cpp` | ✅ 已创建 | 状态机、错误恢复 |
| `src/backends/alsa/alsaoutputworker.h` | ✅ 已创建 | 输出线程声明 |
| `src/backends/alsa/alsaoutputworker.cpp` | ✅ 已创建 | 输出线程实现 |
| `src/backends/alsa/alsaformatnegotiator.h` | ✅ 已创建 | 格式协商声明 |
| `src/backends/alsa/alsaformatnegotiator.cpp` | ✅ 已创建 | 格式协商实现 |

## 依赖修改

| 文件 | 修改内容 | 状态 |
|------|----------|------|
| `src/core/audioplayerbackend.h` | 添加 `LinuxAlsa` 枚举值 | ✅ 完成 |
| `src/core/audioplayerfactory.cpp` | 添加 Linux 平台选择逻辑 | ✅ 完成 |
| `CMakeLists.txt` | 添加 ALSA 依赖和源文件 | ✅ 完成 |

## Phase 6 跨平台审计结果 (2026-06-13)

- 详细评估：`docs/audit/phase6-alsa-completeness.md`
- 完成度评估：~70% 相对 WASAPI 功能对等（本次对齐后提升）
- 已对齐：杜比裸流、PcmSeekCache、startup threshold、startup silence、warmup discard、fade-out
- 剩余差距：诊断事件日志、position anomaly detection、artifact monitoring、buffer quarantine

## 杜比裸流对齐 (2026-06-13)

- 对齐 WASAPI 后端的杜比裸流播放逻辑
- 新增 `rawInputFormatForSource()`：根据文件后缀判断裸流类型（`.mlp`/`.thd`/`.truehd` → truehd，`.eb3`/`.ec3` → eac3）
- CLI 解码器路径（`createFfmpegDecoder` 和 `seekWhilePlaying` 回退）添加 `-downmix` 和 `-f` 参数
- `startPipeline()` 添加 `rawDolbySource` 检测，自动扩容至 64 MiB
- PcmSeekCache 已实现懒初始化（见下方"播放质量对齐"）
- 修改文件：`linuxalsaaudioplayer.h`、`linuxalsaaudioplayer_state.cpp`
- WSL 编译验证通过

## 播放质量对齐 (2026-06-13)

### PcmSeekCache 初始化

- `startPipeline()` 懒初始化 PcmSeekCache，当 libav 解码器可用时创建
- 杜比内容（AC3/EAC3/TrueHD/裸流）默认 64 MiB cache 上限
- 传递给 `LibavSeekDecoderWorker::setSeekCache()`
- `setSource()` 和析构函数中清理 cache

### Startup Threshold

- `startupThresholdBytes()`：NormalStart 200ms、SeekResume 100ms、最低 32768 字节
- `AlsaOutputWorker::run()` 门控：等待缓冲区达到阈值后再写入 ALSA
- 防止启动时 underrun

### Startup Silence + Warmup Discard

- SeekResume profile：注入 8ms 静音帧 + 丢弃 8ms 初始解码帧
- NormalStart profile：无静音注入、无 warmup discard
- 三阶段处理：startup silence → warmup discard → 正常渲染

### Fade-out on Stop

- `requestStopFadeOut()`：触发 80ms 线性 fade-out（1.0→0.0）
- `applyPcmFadeOut()`：应用到 PCM 数据
- `releaseOutputResources()`：fade-out 后等待 100ms 再停止 worker

### 代码变更

| 文件 | 变更内容 |
|------|----------|
| `linuxalsaaudioplayer.h` | 添加 `startupThresholdBytes()` 方法 |
| `linuxalsaaudioplayer_state.cpp` | PcmSeekCache 初始化、startup threshold 计算、configure 参数更新、releaseOutputResources fade-out |
| `linuxalsaaudioplayer.cpp` | PcmSeekCache 清理（setSource + 析构） |
| `alsaoutputworker.h` | configure 添加 silence/warmup/threshold 参数；添加 fade-out 状态和方法 |
| `alsaoutputworker.cpp` | startup silence/warmup/fade-out 实现、run() 三阶段处理 |

## Seek 优化和输出切换 (2026-06-13)

### Seek 优化

- **快速 Seek 路径**：`seekWhilePlaying()` 使用 `snd_pcm_drop()` + `snd_pcm_prepare()` + 重新配置 hw_params，避免完全拆除线程
- **LibavSeekDecoderWorker 集成**：当 libav 解码器可用时，使用 `seekTo()` 保持解码器会话，仅重置 ALSA 设备和输出 Worker
- **FFmpeg CLI 回退**：当 libav 不可用时，重建 FFmpeg 解码器线程，使用 `-ss` 参数跳转
- **PipelineStartupProfile**：引入 `NormalStart`、`SeekResume`、`ActiveSwitchRebuild`、`ErrorRecovery` 四种启动配置
- **Paused 状态 Seek**：teardown 后使用 `SeekResume` profile 重启，复用 ALSA 设备配置

### 输出切换支持

- **ActiveOutputSwitchTransaction**：简化版事务状态机，支持 `DeviceSelection`、`OutputRefresh`、`SystemDeviceChange` 触发器
- **设备变更检测**：`handleAudioOutputsChanged()` 检测设备消失，自动停止播放；设备变更时触发 ActiveOutputSwitch
- **事务流程**：`beginActiveOutputSwitch()` → `applyActiveOutputSwitch()` → `startPipeline(ActiveSwitchRebuild)`

### 代码变更

| 文件 | 变更内容 |
|------|----------|
| `linuxalsaaudioplayer.h` | 添加 `PipelineStartupProfile`、`ActiveOutputSwitchTrigger`、`ActiveOutputSwitchPhase`、`ActiveOutputSwitchTransaction` 枚举/结构体；添加 `seekWhilePlaying()`、`reconfigureAlsaDevice()`、`beginActiveOutputSwitch()`、`applyActiveOutputSwitch()`、`resetActiveOutputSwitch()`、`isActiveOutputSwitchInProgress()` 方法 |
| `linuxalsaaudioplayer.cpp` | 优化 `seek()` 使用快速路径；`setOutputDeviceId()` 和 `refreshOutputConfiguration()` 使用 ActiveOutputSwitch；`handleAudioOutputsChanged()` 检测设备消失 |
| `linuxalsaaudioplayer_state.cpp` | 实现 `seekWhilePlaying()`、`reconfigureAlsaDevice()`、`startPipeline()` 支持 `SeekResume` profile、decoder 创建 lambda；实现 ActiveOutputSwitch 事务 |

### 待验证

- 快速 Seek 在真实 Linux 环境下的延迟表现
- `snd_pcm_drop()` + `snd_pcm_prepare()` 在不同 ALSA 驱动下的兼容性
- LibavSeekDecoderWorker `seekTo()` 与 ALSA 输出 Worker 的线程安全交互
- 设备切换时的音频连续性

## 设备枚举改进 (2026-06-13)

### snd_device_name_hint() 设备枚举

- **enumerateAlsaOutputDevices()**：使用 `snd_device_name_hint(-1, "pcm", &hints)` 枚举系统 ALSA PCM 设备
- **设备过滤**：仅保留 `hw:` 和 `plughw:` 输出设备，过滤输入设备和虚拟设备
- **设备描述**：解析 hint 的 DESC 字段，将换行替换为逗号分隔
- **传输类型**：`hw:` 设备标记为 `ALSA-hw`，`plughw:` 设备标记为 `ALSA-plughw`
- **格式探测**：`probeAlsaDevicePreferredFormat()` 使用 `SND_PCM_NONBLOCK` 打开设备，探测最大采样率、最大通道数和最佳格式（优先级：S32_LE > S24_LE > S24_3LE > S16_LE > FLOAT_LE）
- **设备验证**：`setOutputDeviceId()` 现在验证设备 ID 是否在 ALSA 设备列表中，未知 ID 回退到默认设备
- **设备变更检测**：`handleAudioOutputsChanged()` 使用 ALSA 原生设备列表而非 QMediaDevices

### 接口实现

- **availableOutputDeviceInfos()**：返回 ALSA 原生设备信息列表，包含 hw:/plughw: ID、描述、传输类型、首选格式
- **selectedOutputDeviceInfo()**：返回当前选中设备的 ALSA 原生信息
- **resolveOutputDeviceInfo()**：内部方法，根据 m_selectedOutputDeviceId 解析设备信息
- **availableOutputDevices()**：保持 QMediaDevices 抽象（QAudioDevice 无法表示 ALSA 设备）
- **selectedOutputDevice()**：保持 QAudioDevice 返回（QAudioDevice 限制）

### 代码变更

| 文件 | 变更内容 |
|------|----------|
| `linuxalsaaudioplayer.h` | 添加 `availableOutputDeviceInfos()`、`selectedOutputDeviceInfo()` override；添加 `resolveOutputDeviceInfo()`、`enumerateAlsaOutputDevices()`、`probeAlsaDevicePreferredFormat()` 私有方法 |
| `linuxalsaaudioplayer.cpp` | `setOutputDeviceId()` 增加 ALSA 设备验证；`handleAudioOutputsChanged()` 使用 ALSA 原生设备列表 |
| `linuxalsaaudioplayer_output.cpp` | 实现 `enumerateAlsaOutputDevices()`、`probeAlsaDevicePreferredFormat()`、`availableOutputDeviceInfos()`、`selectedOutputDeviceInfo()`、`resolveOutputDeviceInfo()` |

### 待验证

- `snd_device_name_hint()` 在不同 Linux 发行版的设备名称格式
- `SND_PCM_NONBLOCK` 探测在设备被占用时的行为
- PulseAudio/PipeWire 环境下 hint 返回的设备列表
- 热插拔设备的 hint 刷新时机

## WSL 构建环境 (2026-06-13)

- Ubuntu 24.04.1 LTS (Noble Numbat) on WSL2
- 依赖已确认：qt6-concurrent-dev 在 24.04 中已合并进 qt6-base-dev
- 创建 WSL 设置脚本：`scripts/setup-wsl.sh`
- 创建 WSL 搭建指南：`docs/dev/wsl-setup.md`
- 修正 linux-dev-setup.md 中的包名
- WSL 限制：无法测试 hw: 独占模式、精确格式验证、设备热插拔

## WSL Bug 修复 (2026-06-13)

### 修复内容

1. **startPipeline() 缺少 setPlaybackState(Playing)** — `linuxalsaaudioplayer_state.cpp`
   - 现象：smoke test 报告 playbackStarted=False，虽然音频实际在播放
   - 原因：startPipeline() 从未将状态设置为 Playing
   - 修复：在 `m_audioStarted = true` 之后添加 `setPlaybackState(PlaybackState::Playing)`
   - 验证：日志中 `[automation] state=Playing` 确认出现

2. **play() 忽略存储的 Seek 位置** — `linuxalsaaudioplayer.cpp`
   - 现象：Stopped 状态下 seek 后再 play，总是从 0 开始
   - 修复：`startPipeline(m_outputRecoveryPositionMs)` 替代 `startPipeline(0)`

3. **hw: → plughw: → default 回退链** — `linuxalsaaudioplayer_state.cpp`
   - 现象：exclusive hw: 失败时直接跳到 default，跳过 plughw:
   - 修复：hw: 失败后先尝试对应 plughw: 设备，再回退到 default
   - 应用于：NormalStart 和 SeekResume 两条路径

### 验证结果

- WSL 编译：通过
- 单元测试：通过
- Smoke test：`state=Playing` 正确出现在 automation 日志中
- 音频播放：audioLevel peak=0.088，positionMs 正确推进到 3000

## 单元测试 (2026-06-13)

### AlsaLogic 独立函数测试

- 提取 `rawInputFormatForSource()` 和 `startupThresholdBytes()` 到 `AlsaLogic` 命名空间
- `alsalogic.h/cpp`：纯 Qt 依赖，不包含 ALSA 头文件，可在 Windows 编译
- `linuxalsaaudioplayer_state.cpp`：委托给 `AlsaLogic::` 函数，保持原有行为
- 测试覆盖：9 个 rawInputFormat 测试 + 4 个 startupThreshold 测试
- Windows 构建 + ctest：全部通过（8 个测试套件，含 TestAlsaLogic）
- WSL 构建：AudioPlayer 和 AudioPlayerTests 均编译成功

### 代码变更

| 文件 | 变更内容 |
|------|----------|
| `src/backends/alsa/alsalogic.h` | 新建，`AlsaLogic` 命名空间声明 |
| `src/backends/alsa/alsalogic.cpp` | 新建，独立逻辑实现 |
| `linuxalsaaudioplayer_state.cpp` | 委托 rawInputFormatForSource/startupThresholdBytes |
| `tests/test_alsa_logic.h` | 新建，TestAlsaLogic 测试类声明 |
| `tests/test_alsa_logic.cpp` | 新建，13 个测试用例 |
| `tests/test_main.cpp` | 添加 TestAlsaLogic 到测试运行器 |
| `CMakeLists.txt` | AudioPlayer 和 AudioPlayerTests 添加 alsalogic 源文件 |

## 日期记录

- 2026-06-13: 提取 AlsaLogic 独立函数并添加单元测试（TestAlsaLogic），Windows + WSL 构建验证通过
- 2026-06-13: 搭建 WSL Ubuntu 24.04 构建环境，创建设置脚本和指南
- 2026-06-13: 实现 snd_device_name_hint() 设备枚举，支持 hw:/plughw: 设备区分和格式探测
- 2026-06-13: 实现 Seek 优化（快速路径 + PipelineStartupProfile）和输出切换支持（ActiveOutputSwitchTransaction）
- 2026-06-13: Phase 6 跨平台移植审计完成，生成三份审计文档
- 2026-06-13: 修复 startPipeline 状态转换、play() Seek 位置、plughw: 回退链；WSL smoke test 验证通过
- 2026-06-04: 完成基础实现，待 Ubuntu 编译验证
