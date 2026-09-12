# 离线上混素材生成与 Logic Pro 处理链复用计划

日期：2026-09-13。状态：**设计与交接计划；尚未实施、未试听验收。**

## 1. 要交付什么

做一个属于 AudioPlayer 项目的独立离线工具：输入一份明确指定的立体声文件，输出可直接导入 Logic 的同步单声道 WAV、立体声参考、声道映射和处理报告。主要目标是少伪影、主体稳定，并复用现有 Logic 插件链；不是恢复原始乐器分轨，也不是直接生成 Atmos 成品。

最终主输出为 **PAE 风格的 5.1.2 八轨素材包**：L、R、C、LFE、Ls、Rs、Ltm、Rtm。先完成一个很小的固定矩阵版本，按旧九轨工作流提供有用的基准；不要等待 PAE 音质研究完成才提供离线导出。

~~~text
明确指定的 stereo 文件
  → 离线解码、统一到目标采样率的 float32 PCM
  → 固定矩阵 / 保守 PAE 风格分配
  → 同步 mono WAV + 不参与叠加的 stereo reference
  → Logic 模板副本：复用插件链，确认声道摆位
  → Logic 内调整、监听、最终 Atmos 导出
~~~

第一版不做实时播放、插件宿主、AI 分轨、Sony DLL 接入、ADM/JOC 编码、双耳渲染器、自动修改 Logic 工程。Halo 留在用户已有的 Resolve 中作人工对照，无需新购插件。

### 已确认的用户条件

- 使用截图中的 96 kHz 工程；旧轨名为 L/R/C/LFE/Lm/Rm/Ls/Rs/Mono。
- 按用户所述标准位置建立旧模板映射：L/R 前方，C 中置，Lm/Rm 侧环绕，Ls/Rs 后环绕，Mono 为此前提及的头顶单声道补充。
- 新 PAE 输出改为 5.1.2，不再生成两组重复水平环绕。
- 不喜欢 AI 分离的音色损伤；已有 Halo Upmix，在 Resolve 中使用。
- 提升 C 和复制旧 SW 到头顶是用户的混音习惯；生成器不擅自烘焙现有 Logic 增益、Ozone 或自动化。
- 具体插件参数、各轨实际滤波和歌曲自动化未获完整工程验证。位置约定已明确，导入仍需单轨试听检查。

## 2. 已有证据与实施边界

以下是现有资料，不是本次新运行结果：

| 内容 | 现状及含义 |
|---|---|
| AudioPlayer 多声道传输 | 已有 1–8 声道布局与 WASAPI mask；不等于已有上混算法 |
| AudioPlayer libav | 已有解码与 swresample 格式转换，可参考其配置；不要修改生产播放 worker 来做离线任务 |
| Windows Spatial Audio | 现有 5.1.2 静态输出是另一条监听路径；本方案不依赖它，也不借它声明 Atmos 导出 |
| 旧 DSEE safety host | 部分旧状态文档记录 graph 尚未启用，不能概括为所有当前 DSEE 路径都不可用 |
| 新 mapped DSEE 输出 | AAC-LC 同源记录含 codec 3、210 kbps、48→192 kHz，以及不只是普通升采样的 PCM 差异；不能推导所有格式或感知等价已验证 |
| FFmpeg slim runtime | 构建脚本包含 pan/aresample，不应假定存在 surround；部署时查实际能力 |
| 已有 FFT/WAV 辅助代码 | 可参考纯 FFT 和 IEEE float WAV 写法；不能把整个 BRIR/Atmos 导出类拖入本工具 |

本地导航路径（AudioPlayer 根目录为 D:/AI/Codex/AudioPlayer）：

- src/backends/ffmpeg/libavseekdecoderworker.cpp：解码、swr 配置、现有 downmix 条件。
- src/backends/shared/audioutils.h：声道布局命名。
- src/backends/wasapi/windowswasapiaudioplayer_worker_spatial.cpp：现有 5.1.2 路径边界。
- tools/atmos-render/radix2-fft.h 和 .cpp：现有 float FFT；实例含可变工作区，不跨线程共享同一实例。
- tools/atmos-render/i0p-offline-output.cpp：可参考 WAV 写法；其类依赖 BRIR 且有整段缓存，不直接作为长文件导出器。
- CMakeLists.txt：现有 libav、Qt Core、测试与独立工具组织方式。
- D:/AI/Codex/DSEE-Capture/docs/dsee-config-ab-status.md：以末尾较新的映射/A-B 记录为准。
- D:/AI/Codex/DSEE-Capture/scripts/build-ffmpeg-dsee.ps1：检查 runtime 能力，不能由文件名推断。

第一步重新读实际 checkout 的 AGENTS.md 和相关构建约定。文件路径是导航，不保证其他模型拿到的分支与本次完全一致。

## 3. 两种素材包及轨道映射

### 3.1 旧流程基准：logic9-vmbus-legacy-v1

| 文件 | 内部语义 | 旧 Logic 位置 |
|---|---|---|
| 01_L.wav | front_left | 左前 |
| 02_R.wav | front_right | 右前 |
| 03_C.wav | center_sum | 中置 |
| 04_LFE.wav | legacy_fullband_sum | 沿用旧 LFE 槽；必须知道它是全频和信号 |
| 05_Lm.wav | side_left_difference | 左侧 |
| 06_Rm.wav | side_right_difference | 右侧 |
| 07_Ls.wav | back_left_difference | 左后 |
| 08_Rs.wav | back_right_difference | 右后 |
| 09_Mono.wav | top_mono_sum | 头顶单声道补充 |

特别约定：04 的文件名是为兼容旧模板保留的 alias，**内容不是低通后的真实 LFE**。如果 Logic 原来对该轨低通，导入后仍会经过该处理；生成器不猜测或复制滤波。09 是同一个全频和信号的另一份文件。真正的 LFE 默认静音的规则只属于下一个 PAE profile。

公式（输入记作 xL、xR，均为 canonical PCM）：

~~~text
01 = xL
02 = xR
03 = 0.2 * (xL + xR)
04 = 0.5 * (xL + xR)       # legacy_fullband_sum，不是静音
05 = 07 = 0.7 * (xL - xR)
06 = 08 = 0.7 * (xR - xL)
09 = 04
~~~

公式参考 Voicemeeter UP MIX TV；不包括它的 EQ、压缩、输出重采样、实际录制与渲染行为，不能命名为 bit-perfect Voicemeeter clone。C 的额外 boost 继续留在 Logic。该模式不承诺标准下混可还原，报告 exact_reconstruction_applicable=false；公式校验与下混校验是不同测试。

### 3.2 主方案：pae-5.1.2-conservative-v1

| 文件 | 稳定逻辑 ID | 位置/内容 |
|---|---|---|
| 01_L.wav | front_left | 左前残差信号 |
| 02_R.wav | front_right | 右前残差信号 |
| 03_C.wav | center | 保守提取的中置成分，不等于独立人声 |
| 04_LFE.wav | lfe | 第一版全零，与其他轨等长 |
| 05_Ls.wav | surround_left | 左环绕 |
| 06_Rs.wav | surround_right | 右环绕 |
| 07_Ltm.wav | top_middle_left | 左顶部 |
| 08_Rtm.wav | top_middle_right | 右顶部 |

5.1.2 是本包的扬声器位置约定，不声称 Logic 有一个名为 5.1.2 的 Atmos bed 选项。Logic 的 Atmos 工程声床可选 5.1、7.1、7.1.2；本包通过 mono 轨分配到合适的 7.1.2 声床位置，或经明确设置的对象轨使用。LFE 使用声床的 LFE 路由。不要把它当成含对象元数据的 ADM 文件。

不输出旧版 Mono；它已被两条独立命名的顶部素材取代。两条顶部素材不意味着恢复了原录音高度，也不承诺与环绕内容统计独立。

默认只交付 split mono，避免 8 声道 WAV 在 7.1 与 5.1.2 之间产生隐式布局歧义。多声道交错 WAV 可另开阶段，不能只设置 channels=8。

## 4. 技术实现选择

实施根目录建议：D:/AI/Codex/AudioPlayer。新增路径均为**拟议**，尚不存在工具或命令：

~~~text
tools/offline-upmix/
  main.cpp                         参数、任务状态、进度、退出码
  offline-decoder.{h,cpp}           独立 libav 解码与一次 SRC
  profile.{h,cpp}                   两个版本化 profile、文件角色
  matrix-upmix.{h,cpp}              M1 纯函数
  stft-stream.{h,cpp}               G3 才加入
  conservative-pae.{h,cpp}          G4 才加入
  wav-stem-writer.{h,cpp}           流式 WAV、header 回填
  manifest.{h,cpp}                 JSON、哈希、来源、参数
  job.{h,cpp}                      单任务生命周期
  tests/                          合成输入和独立校验
  CMakeLists.txt
scripts/run-offline-upmix-tests.ps1  后续新增的定向测试入口
~~~

用 native C++、现有 Qt Core/libav 依赖；DSP 核心不依赖设备、GUI 或播放状态。参考现有解码配置，另写短小的离线 decode loop，不复制整个播放 worker。第一版只要求明确的两声道 WAV 输入：PCM16/24/32 和 IEEE float32；通过 libav 解码，不自行写完整 WAV 解码器。

支持 44.1/48/96/176.4/192 kHz 输入，默认目标 96 kHz；G1 必须覆盖 192→96 和 176.4→96，以便接现有 DSEE WAV。其他容器/codec 扩展可后置，不影响 WAV 工作流。拒绝多声道输入，不能自动 downmix；拒绝空音频、损坏数据与非有限值。

离线工具使用独立 target，例如 OfflineUpmix、OfflineUpmixTests。根 CMake 只增加 opt-in 子目录/开关，不改变 AudioPlayer 播放器默认 target、打包内容与现有测试行为。构建开关建议 AUDIOPLAYER_BUILD_OFFLINE_UPMIX=ON，具体库路径沿用当前工程变量，不硬编码本机安装路径。不新增依赖下载，不改全局 FFmpeg 构建。

## 5. 输入时间轴、采样率与文件契约

- CLI sample-rate 为 source、48000 或 96000；默认 96000。source 模式保留实际源率，不是把头信息改为源率。
- SRC 使用现有 swresample，固定并记录实际配置及库版本。同率不重复 SRC。不得叠加 loudnorm、dither-to-integer、自动 limiter 或逐轨 normalize。
- canonical PCM 是解码/SRC 完成后的统一 float32 时间轴。所有数值重建测试与该时间轴比较，不拿 192 kHz 输入逐样本比较 96 kHz 输出。
- SRC 必须 drain；实际 canonical frame count 为输出实际样本数。报告源率、目标率、输入解码帧数、canonical 帧数、首 PTS（若已知）和源区间。
- 原始参考与全部 stem 均从 canonical 第 0 帧起、长度一致；不独立裁掉各轨静音、不逐轨对齐、不删除源头已有静音。
- STFT padding 只用于计算，最终裁回 canonical 区间。它不是混响尾巴。真实新建效果尾巴第一版不存在；SRC drain 属于 canonical，不能随意丢掉。
- 默认全局增益 0 dB。显式 linked global gain 同时作用于参考和所有 stems，并记录；参考重建测试在这一增益之后比较。
- 输出 IEEE float32 little-endian WAV。正确写 fmt、fact、data 与 RIFF size，使用 64 位内部计数。哈希与指标在文件 finalize 后确定。
- float 样本超过 ±1 不等于已经削波：保留并报告 peak、samples_over_unity。不能自动截断，不能仅因此给格式测试 FAIL；另外标示下游余量需要检查。
- NaN/Inf、磁盘写失败、帧数不一致属于 FAIL，不得替换为静音、自动降级或写 PASS。
- RIFF 大小字段上限按整个 RIFF 块及 data/fact 限制计算，不只看 data 是否超过 4 GiB。已知长度预检；未知长度每次追加都检查，超限则保留失败运行，拒绝发布。RF64 暂不做。

长文件内存应与 chunk、FFT 窗口数和通道数有关，不与整曲时长线性增长。相同 build/profile/参数下，I/O chunk 大小不能改变 DSP 时间轴。

## 6. PAE 风格算法的可执行设计

本节为项目自己的**保守工程启发式**，不是所引论文的完整实现、不是 Halo 克隆。先用合成信号与真实音乐验证；没有听感收益就保留 M1，不以复杂度作为进步。真正的旋转/PCA/Wiener PAE 或 PL/PC/PR 方向估计需另设算法版本，不能混入本版本。

### 6.1 先把 STFT 旁路做对

| canonical 采样率 | FFT N | hop H |
|---|---:|---:|
| 44100 / 48000 | 2048 | 512 |
| 96000 | 4096 | 1024 |

其他 canonical 率不支持本算法；可明确选择 96000 重新导出，不能静默改 N 或更改文件头。

使用 periodic Hann：w[n]=0.5-0.5*cos(2*pi*n/N)。固定窗口原点，不随 I/O chunk 重置。原信号前后各补 N 个零，并补到可完成最后一个 hop。对窗后样本做未归一化 forward FFT；记原尺度复数谱为 XL、XR。

ISTFT 必须是与 forward 配套的 inverse（包括恰好一次 1/N），乘同一窗、overlap-add，再逐样本除以累计 sum(w*w)。先确认复用 FFT 的 inverse 是否已除 N，不能重复归一化。两侧 padding flush 后统一裁回原 canonical 范围；裁回范围内 denominator 必须大于 1e-12，否则 FAIL。

可复用现有 float FFT。协方差、OLA 和指标用 double 累加，最终 float32 写出。没有要求先重写一套 double FFT。

### 6.2 统计与原始软掩码

只用归一化统计谱 ZL=XL/N、ZR=XR/N 更新统计；后续处理仍乘原尺度 XL/XR，避免多除一次 N。

每个正频率 bin 的统计从零初始化，按固定 hop 更新：

~~~text
alpha = exp(-H / (fs * 0.080))
pLL = alpha*pLL_prev + (1-alpha)*abs(ZL)^2
pRR = alpha*pRR_prev + (1-alpha)*abs(ZR)^2
pLR = alpha*pLR_prev + (1-alpha)*ZL*conj(ZR)

eps = 1e-20
s = pLL + pRR
r = sqrt(max(pLL*pRR, 0))
gamma = clamp(abs(pLR) / max(r, eps), 0, 1)
b = clamp(2*r / max(s, eps), 0, 1)
rho = clamp(real(pLR) / max(r, eps), -1, 1)
c_target = clamp(2*real(pLR) / max(s, eps), 0, 1)
a_target = ambient_amount * b * (1-gamma)
~~~

默认 ambient_amount=0.25，范围 [0,0.5]。gamma 是经过统计平均的相干度幅值，不能改为单个 XL*conj(XR) 的归一化值；后者对单点观测会退化。

### 6.3 平滑与保守回退

对 a_target、c_target 分别做一次三 bin [1,2,1]/4 平滑，边界复制端点；然后做 tau=20 ms 的时间 one-pole，系数 exp(-H/(fs*0.020))，状态从零开始。clamp 到 a∈[0,ambient_amount]、c∈[0,1]。

最后应用当前 bin 的 guards：

- s<1e-12：quiet，a=c=0。
- min(pLL,pRR)<1e-6*s：hard-pan，a=c=0。
- rho<−0.8 且 gamma>0.8：强反相，a=c=0。

触发 guard 时同步清零该 bin 的掩码平滑状态，避免解除时释放旧掩码；统计状态仍连续更新。不对任意负 real(pLR) 触发 guard，避免弥散信号统计波动导致频繁开关。保留 Hermitian 对称；DC/Nyquist 虚部置零。

guard 代表“该处留在前方”，不代表整块切换到 M1。禁止遇到低置信度就丢声、瞬时更换算法或把异常藏成静音。这些阈值本身仍可能产生可闻调制，必须用瞬态和真实音乐判断；不能写成低伪影已证明。

### 6.4 分解与 5.1.2 分配

以下都是复数谱，a/c 为上述最终实数掩码：

~~~text
AL = a*XL                      AR = a*XR
PL = XL-AL                     PR = XR-AR
C = center_amount * c*c * (PL+PR)/2

Ls  = surround_gain * AL        Rs  = surround_gain * AR
Ltm = height_gain * AL          Rtm = height_gain * AR
LFE = 0

d = 1/sqrt(2)
h = 0.5
FL = XL - d*C - d*Ls - h*Ltm
FR = XR - d*C - d*Rs - h*Rtm
~~~

默认 center_amount=0.5（范围 [0,1]）、surround_gain=0.8（范围 [0,1]）、height_gain=0.2（范围 [0,0.5]）。它们是实验初值，不是声学标准。所有参数先用于生成 C/环绕/顶部，再计算 FL/FR 残差。新增参数或算法变化必须更新 profile 版本或完整参数哈希。

该简化版本的环绕和同侧顶部来自同一 AL/AR，是比例相关的环境素材，不是四个独立提取声源。先听是否有用，再决定是否需要去相关；第一版不加延迟、全通或人工混响。LFE 先留空，后续如要低通派生必须单独定义滤波和增益。

### 6.5 重建能证明什么

定义本项目的参考下混矩阵 D：

~~~text
L_check = FL + d*C + d*Ls + h*Ltm
R_check = FR + d*C + d*Rs + h*Rtm
LFE weight = 0
~~~

代入上式可还原 XL/XR；经过一致的 ISTFT、裁切和全局增益，应该数值上接近导出的 stereo reference。D 只用于项目校验，**不是 Dolby/Logic 的标准下混或双耳算法**。

重建通过不等于分离正确、总多声道能量不变、无相位染色或无水声。它也可能通过“全部留在前方”的无效上混，所以测试必须额外检查正确的非零/零分配行为。用户在 Logic 里加 C gain、Ozone 或复制信号后不再享有这一数学承诺。

## 7. 输出目录、来源与任务状态

示例：

~~~text
chosen-output-parent/
  track-pae512-<runId>/          只有完成的目录可导入
    stems/01_L.wav ... 08_Rtm.wav
    reference/stereo_reference.wav
    manifest.json
    validation.json
    logic-import.md
    COMPLETE
~~~

reference 必须标 additive=false，并放在独立目录，防止全选 stems 时叠加原曲。可选 difference WAV 只放 diagnostics，不放 stems。目录每次唯一；不修改已有录音、模型、日志、歌曲文件。

事务规则：

1. 在明确指定的输出父目录下建立唯一 .partial-<runId>，创建前核验解析后的路径。
2. 输入 probe 后记录 job 状态，逐块写本次文件；定期更新进度。
3. 取消或失败：关闭句柄，尽量写 cancelled/failed 报告，保留本次 partial，禁止 COMPLETE。
4. 成功：关闭、回填所有 WAV，独立复读 header/帧数/哈希，完成验证与报告。
5. 同卷将整个 partial 目录改名到唯一最终名；成功后最后写 COMPLETE。最终名存在则失败，不能覆盖。
6. 若 rename/marker 写入失败，返回非零并保留现场；没有 COMPLETE 的目录都不能当作完成包。

退出码拟定：0=数值与文件交付完成；2=参数/输入拒绝；3=解码/SRC 失败；4=DSP/验证失败；5=文件/事务失败；130=取消。退出 0 不代表人工试听 PASS。不必为了测试取消而删除输出目录。

来源字段独立于算法：

- ordinary_stereo：普通输入；不声称 DSEE。
- user_reported_dsee：用户称为 Music Center/Voicemeeter 内录；允许使用，真实性未独立确认。
- mapped_dsee_experiment：关联具体 DSEE 工具报告/hash，只声称报告覆盖的 PCM 层。
- verified_renderer_boundary：需要实际可验证的 renderer 前后边界证据，不能仅由用户选项升级。

不得因 DSEE 来源未验证而阻止普通上混，但报告必须如实。路径、容器元数据、提交 PCM、renderer 边界、endpoint 和听感是分开的证据层。

## 8. Manifest 最小契约

正式实现需提供 schema 与完整有效示例。下面是结构示例，尖括号内容为占位；不是已生成的测试结果：

~~~json
{
  "schema": "audioplayer.offline-upmix.v1",
  "run_id": "<unique-id>",
  "input": {
    "path": "<absolute-path>",
    "sha256": "<hash>",
    "provenance": "user_reported_dsee",
    "source_sample_rate": 192000,
    "source_channels": 2,
    "source_evidence": null
  },
  "processing": {
    "preset": "pae-5.1.2-conservative-v1",
    "target_sample_rate": 96000,
    "canonical_frame_count": 96000,
    "global_gain_db": 0,
    "latency_compensated": true,
    "output_start_frame": 0,
    "tail_policy": "canonical_length_after_src_drain",
    "params": {
      "fft_size": 4096,
      "hop": 1024,
      "statistics_tau_ms": 80,
      "mask_tau_ms": 20,
      "ambient_amount": 0.25,
      "center_amount": 0.5,
      "surround_gain": 0.8,
      "height_gain": 0.2
    },
    "decoder_version": "<version>",
    "resampler_configuration": "<actual-options>",
    "build_revision": "<commit-plus-dirty-state>",
    "parameter_hash": "<hash>",
    "reference_downmix": {
      "id": "project-pae512-ref-v1",
      "order": ["L", "R", "C", "LFE", "Ls", "Rs", "Ltm", "Rtm"],
      "matrix": [[1, 0, 0.7071067811865476, 0, 0.7071067811865476, 0, 0.5, 0],
                 [0, 1, 0.7071067811865476, 0, 0, 0.7071067811865476, 0, 0.5]]
    }
  },
  "outputs": [],
  "reference": {"path": "reference/stereo_reference.wav", "additive": false},
  "validation": {
    "numeric": "NOT_RUN",
    "file_contract": "NOT_RUN",
    "logic_mapping": "NOT_RUN",
    "listening": "NOT_RUN"
  },
  "transaction": {"state": "planned"}
}
~~~

outputs 完成态必须恰好包含对应 profile 的 8 或 9 项。每项字段：logical_id、display_alias、semantic_type、position_class、相对 path、channels=1、sample_format=ieee_float32_le、sample_rate、frame_count、sha256、peak、rms、samples_over_unity、nonfinite_count、source_formula。reference 也要有相同音频指标与哈希。

NOT_RUN 只用于未运行；运行后每项为 PASS、FAIL 或 INCONCLUSIVE，并附 reason/evidence_path。人工项未确认应为 INCONCLUSIVE，不强制把整个可用文件包判为失败。旧矩阵 reference_downmix 为 null，不伪造 exact 标志。

## 9. 验收标准：防止“数学通过但没做上混”

数值阈值是本计划的工程验收线；实施者不能为了通过而放宽。需要改时提交原始残差与原因。测试对规范化峰值 ≤1 的合成输入进行；源幅度更大时另报相对误差，不用它规避基础测试。

| 测试 | 必须检查 |
|---|---|
| M1 单边/同相/反相 | 按独立标量 oracle 核对每轨公式，max abs error ≤2e-7；特别验证 04=09、05=07、06=08 |
| WAV/SRC | PCM16/24/32/f32 两声道 WAV；同率、192→96、176.4→96；正确 drain、计数、无声道互换，不能重标头信息 |
| STFT 旁路 | 首/末样本、长度 1、N−1、N、N+1、非整 H、跨 chunk 脉冲；裁后帧数精确一致 |
| PAE 下混 | 文件复读后的 D*stems 对 reference：max abs ≤1e-5；非静音输入相对 RMS ≤−90 dB；禁止自动寻找 lag/拟合 gain 后再宣告通过 |
| PAE 同相 mono | C 有非零有效输出，环境/顶部近零；不能只用 FL/FR passthrough 冒充 PAE |
| PAE 硬左/硬右 | 在该独立测试从零状态开始时内容留原侧前方，C/环境/顶部近零，无左右交换 |
| PAE 强反相 | 从零状态的 R=−L，C/环境/顶部近零，前方保留输入，不能丢掉侧信号 |
| PAE 环境样本 | 固定 seed 的独立左右宽带噪声，预热 ≥0.5s 后环境/顶部有可测非零输出；记录能量比例，顶/环比应服从配置 |
| 静音 | 所有声道精确零，无 NaN、自动噪声或 epsilon 注入音频 |
| Chunk 一致 | 257、4096、65536 帧分块，同 binary/参数比较解码后的 PCM；理想 hash 相同，否则 max abs ≤1e-7 并解释；不能只比较带 runId 的 JSON |
| 异常 | 空输入拒绝；NaN/Inf、截断输入、disk-full 模拟、RIFF 超限、取消均无 COMPLETE，不覆盖已有目录 |
| 全曲流式 | 1 分钟与一首完整曲；内存不随曲长线性增加、进度和取消可用、所有输出同起点同帧数 |
| 人工 | Logic 映射、瞬态、人声稳定、环绕泄漏、双耳染色；未试听只能 INCONCLUSIVE |

相对 RMS = 20*log10(rms(error)/rms(reference))；近静音参考（rms<1e-8）不用该比值，使用绝对误差；全零测试单列。对于要求近零的归一化合成测试，peak≤1e-6。不要把频谱更满、人声更响、文件存在或 exit 0 当作音质验收。

至少保留三个可辨识对照：旧矩阵、PAE、用户手动 Halo 结果。Halo 与 PAE 使用相同 stereo 输入、目标率和区间；未控制版本/参数的 Halo 不作数值 oracle。先旁路各轨 Ozone 比较上混，再统一启用处理链检查实际用途。试听可用独立监听增益匹配响度，不更改原 stem；匹配值和方法写记录。

## 10. 在 Logic 里复用处理链

1. 复制旧 96 kHz 工程为新的上混模板，保护原工程和原素材。
2. 旧九轨包可以沿用旧轨名；PAE 八轨包必须新建/重分配对应角色，不能依文件排序替换旧九轨。
3. PAE 的 Ls/Rs 是一对环绕，不同时复制到旧侧/后两对；Ltm/Rtm 是顶部，不使用原来的单个 Mono 对象代替。
4. 复制已有的插件链设置到相应新轨，先不启用额外的原曲轨叠加。reference 单独静音、只用于切换对照。
5. 所有 stem 放到同一插入点。若替换同一首歌的旧内录，先用 stereo reference 检查旧内录前导静音/偏移，统一移动全部轨，不能分别对齐。
6. 复用插件链不等于复用另一首歌的音量自动化、区域裁切或 Tempo/Flex。试听时避免自动跟随节拍/拉伸；歌曲专用自动化由用户决定。
7. 逐轨 solo 验证位置，特别是旧 04 全频和信号与新 04 静音 LFE 的区别。Ozone 的频段、压缩、限幅及延迟均可能改变结果，不能把这些影响归给上混。
8. 检查 Dolby 双耳和实际使用的 Apple 监听模式（如使用），再由 Logic 导出最终 Atmos。工具不替代此流程。

不必重新搭建全部 Ozone 链，但 9→8 的位置映射需要做一次。可把确认后的八轨工程保存为今后的专用模板。

## 11. DSEE 如何纳入、如何不阻塞项目

第一版将 DSEE 看作输入来源：已有 Music Center 内录或 mapped DSEE WAV 都可离线处理，使用各自证据标签。保留其原始高采样率文件，目标 96 kHz 是为 Logic 素材生成的独立副本。

“DSEE→PAE”与“PAE→分声道 DSEE”尚无最优顺序结论。本计划不默认对每个上混声道单独调用 DSEE，因为调用契约、分组、延迟、增益和跨声道关系需要独立验证。

后续实验单独成阶段：

- 同源普通 stereo 与已知 DSEE stereo 分别上混，匹配区间/试听响度，记录来源。
- 若研究上混后逐声道 DSEE，处理结果分目录，重新验证同步与失真；不能继承前级 exact 下混标志。
- “用 dry 分析、把规则作用到 DSEE 音频”还需处理 SRC、延迟与新增高频，第一版不实现。
- 不做“不同配置能运行即证明 DSEE 生效”的验收。mapped AAC PCM 证据与 Music Center/监听等价分别报告。

## 12. 分阶段交给其他模型

| 阶段 | 工作与边界 | 交付/放行 |
|---|---|---|
| G0 环境核对 | 只看明确路径、构建与 libav/FFT API，确认无路径冲突；不重新调研所有音频技术 | 差异清单；本计划一致时直接进入已授权的 G1 |
| G1A 算法/角色核心 | 固定矩阵、两套角色定义、独立 oracle；不写 PAE | M1 数值 PASS；文件名/语义一致 |
| G1B 解码/导出 | 离线 libav/SRC、WAV、manifest、事务、取消、定向测试 | 同步九轨包；数值/文件 PASS |
| G2 首次实用验证 | 用户指定源，1分钟/全曲、导入说明和旧模板检查 | 可以实际交给 Logic；人工项可暂 INCONCLUSIVE |
| G3 STFT 基础 | 只做旁路、window/OLA/padding/chunk 测试 | 旁路重建通过才允许掩码算法 |
| G4 PAE 5.1.2 | 本计划完整 masks/residual、八轨导出、参数记录 | 数值/文件/非退化分配测试 PASS |
| G5 听感选择 | 同源矩阵/PAE/Halo，先无效果再复用链，用户评价 | 决定 PAE 是否作为日常默认；不满意就保留矩阵 |
| G6 可选 UI | G5 通过后再给 AudioPlayer 加文件选择/导出/进度界面 | 复用同一离线 job；不重写播放后端 |

实现规模与不确定性：G1 是较低风险的工程任务；G3/G4 数学与边界风险较高，应分开审查；G5 不能用更多代码保证成功。第一轮只交 G0/G1，不让便宜模型一次吞下所有阶段。每阶段预算到交付包，而不是承诺未经测量的小时数或价格。

拟议构建命令（仅作目标约定，当前尚不能直接执行）：

~~~text
cmake --build <configured-build-dir> --target OfflineUpmix OfflineUpmixTests
ctest --test-dir <configured-build-dir> -R OfflineUpmix --output-on-failure
~~~

实施者需新增定向测试脚本并返回在本机实际成功的命令。若修改根构建/共享代码，按 AudioPlayer 的 scripts/run-tests.ps1 和 scripts/validate-all.ps1 完成相应回归；不要为了离线音频生成启动 WASAPI、Music Center 或设备播放。

交回必须含：修改文件、diff、真实命令及退出码、报告/素材绝对路径、每一证据层结果、仍未验证项。不提交/推送，除非用户或负责审查者另行授权。遇到失败修复当前阶段；不能降低阈值、假造 PASS 或顺手扩到下个阶段。

## 13. 资料来源与结论范围

- [Voicemeeter Banana 手册](https://vb-audio.com/Voicemeeter/VoicemeeterBanana_UserManual.pdf)，Bus Modes / UP MIX TV（所核对版本第30页）：用于固定矩阵，不用于宣称录制链完全相同。
- [PAE 与中置提取研究，EUSIPCO 2022](https://eurasip.org/Proceedings/Eusipco/Eusipco2022/pdfs/0000299.pdf)：支持一般主声/环境分解方法与假设；本计划启发式掩码与数值参数为独立工程提案，非论文复现。
- [Halo Upmix](https://nugenaudio.com/haloupmix/)：了解既有插件用途；没有本次实测质量排名。
- [Logic Atmos 工程与声床](https://support.apple.com/guide/logicpro/create-a-spatial-audio-dolby-atmos-project-lgcp47c1ef2c/mac)：区分混音素材、声床和最终导出。
- [Logic 项目采样率](https://support.apple.com/guide/logicpro/set-the-project-sample-rate-lgcpce0958b8/mac)：沿用现有96 kHz，避免误改工程率。
- [FFmpeg surround](https://ffmpeg.org/ffmpeg-filters.html#surround)：是另一个可选上混比较器，不是本计划算法的数值真值，不是现有 slim runtime 的保证能力。

本次仅交付设计文档，没有新增音频、运行算法或改动实现状态；所有待实施命令、参数、阈值均已按计划而非完成事实表述。
