# 离线上混：交给实施模型的提示词

配套文档：[详细计划](offline-upmix-logic-plan.md)。两份一起交给实施模型；只有聊天上下文不够。
主计划以 PAE 5.1.2 八轨为目标，旧九轨固定矩阵是先做的可用基准。
当前是计划，工具尚未实现。不要把下列示例命令写成已运行结果。

## 1. 第一次只发送这一段：G0 + G1A

~~~text
请在 D:/AI/Codex/AudioPlayer 中实施离线 stereo 上混的 G0/G1A。
先读本仓库 AGENTS.md、docs/dev/agent-workflow.md，
以及 D:/AI/Codex/AudioPlayer/docs/dev/offline-upmix-logic-plan.md。
这次授权只到固定矩阵、profile/角色定义、独立合成测试，不做完整 PAE。

先运行 git status --short，保留已有修改和全部录音/日志/模型/构建产物。
核对现有 Qt Core/libav/CMake/测试入口；不要全仓库重新做音频调研。
执行前用几句话列出实际计划修改的路径。

允许修改：
- 新增 tools/offline-upmix/profile.{h,cpp}
- 新增 tools/offline-upmix/matrix-upmix.{h,cpp}
- 新增该目录内的定向测试和 CMakeLists.txt
- 根 CMakeLists.txt 只增 opt-in 独立测试 target/subdirectory，保持播放器默认行为
- 新增 scripts/run-offline-upmix-tests.ps1（若当前阶段必要）
- 必要的窄状态记录 docs/bug/offline-upmix-status.md 及其索引条目

不修改播放器 worker、设备切换、现有 Atmos/JOC/BRIR 实现、Sony 目录、
DSEE-Capture 代码、音乐库或任何已有音频。不下载依赖，不 commit/push。

必须定义两个角色集：
A. logic9-vmbus-legacy-v1，9轨：
01_L、02_R、03_C、04_LFE、05_Lm、06_Rm、07_Ls、08_Rs、09_Mono。
Lm/Rm=侧环绕，Ls/Rs=后环绕，Mono=头顶补充。
B. pae-5.1.2-conservative-v1，8轨：
01_L、02_R、03_C、04_LFE、05_Ls、06_Rs、07_Ltm、08_Rtm。
本次只定义 B 的角色，不实现 B 算法；调用未实现算法必须明确拒绝。

A 的逐帧公式（输入 xL/xR）：
01=xL; 02=xR; 03=.2*(xL+xR); 04=.5*(xL+xR);
05=07=.7*(xL-xR); 06=08=.7*(xR-xL); 09=04。
04 的 alias 虽是 LFE，但语义必须是 legacy_fullband_sum，不是低通LFE或静音。
不要烘焙用户在 Logic 的 C 增益、Ozone 或自动化。
不声称 bit-perfect Voicemeeter、不声称标准下混完美还原。

按主计划第9节做独立 oracle、mono/hard-pan/anti-phase/silence/非有限值测试。
归一化输入 max abs error <=2e-7；不能调用被测矩阵函数生成期望值。
真实执行构建和测试；不存在的命令应先实现/核对，不能报告“应该通过”。

完成后停止在 G1A，交回：
修改文件与 diff、真实命令及退出码、测试报告绝对路径、
PASS/FAIL/INCONCLUSIVE 分层结果、未验证事项、git diff --check 和 git status。
不要顺手实现解码器、PAE、实时播放或 Atmos 编码。
~~~

## 2. 审查通过后发送：G1B + G2

~~~text
继续本计划 G1B/G2，复用已验收的矩阵与 profile。
在 tools/offline-upmix/ 内新增独立离线 decoder、job、WAV writer、manifest、
CLI 与定向测试。根 CMake 只增加独立工具/测试的必要接线；
不改生产 LibavSeekDecoderWorker 或输出后端。

首版输入只要求明确指定的两声道 WAV：PCM16/24/32 和 IEEE float32。
复用现有 libav/swresample；192->96、176.4->96 必须可用。
默认输出96k，可选source/48k/96k；多声道输入拒绝，不能自动downmix。
不扫描库，不新增依赖下载，不调用DSEE，不启用设备播放。

实现主计划第5/7/8节的严格文件、时间轴、SRC drain、事务和来源契约。
输出9条同步mono float32 WAV；独立reference目录、不参与叠加。
全部轨同起点同帧数。不得逐轨normalize、削波、limiter、删除首尾静音。
浮点超过unity报告即可；NaN/Inf或文件/帧数错误FAIL。
保留failed/cancelled partial，COMPLETE最后发布；不能覆盖已有输出。

CLI至少含 --input、--output-dir、--preset、--sample-rate、
--global-gain-db、--chunk-frames；提供 --help 与取消。
参数含义、目标名与退出码按主计划；所有示例最终换成实际已验证命令。

源文件由用户明确指定。没有真实文件路径时，完成合成测试与导出包，
并只询问一个所需路径，不擅自搜索歌曲或拿其他任务的录音。
真实音乐仅标数值/文件层结果；未人工试听为INCONCLUSIVE。

通过定向测试后按所改共享/构建范围运行项目回归。
交回一个可导入Logic的完整目录和报告、命令、diff、git状态。
停止在G2，不实施PAE。
~~~

## 3. 审查通过后发送：G3，STFT 旁路

~~~text
只实现主计划第6.1节的streaming STFT/ISTFT旁路与第9节相关测试。
可编译复用现有Radix2Fft源码，不修改共享FFT、不耦合BRIR/Atmos类。
明确forward/inverse归一化；固定hop时间轴；正确padding、OLA分母、flush、裁切。
44100/48000:N2048,H512；96000:N4096,H1024。
其他canonical率明确拒绝。

先验证首末脉冲、短到1帧、非整窗/hop/chunk、静音、随机信号和chunk一致性。
同一canonical输入复读输出max abs<=1e-5，非静音relative RMS<=-90dB。
不通过就修复STFT，不能调阈值或加自动lag/gain拟合。
不实现PAE masks或“看似空间化”的效果。
交回原始误差、测试报告和真实命令后停止。
~~~

## 4. 审查通过后发送：G4，PAE 5.1.2

~~~text
按主计划第6.2至6.5节逐项实现pae-5.1.2-conservative-v1。
保持统计谱与音频谱尺度分离、统计/掩码状态跨chunk连续、
平滑次序、quiet/hardpan/anti-phase guards及Hermitian对称。
不能用单个时频点的“coherence”替代平滑协方差，
不能改成丢弃M/S部分内容的简化算法，不能把普通M/S称作独立人声。

输出L/R/C/LFE/Ls/Rs/Ltm/Rtm八轨：
AL=a*XL; AR=a*XR; PL=XL-AL; PR=XR-AR;
C=.5*c*c*(PL+PR)/2; Ls=.8*AL; Rs=.8*AR; Ltm=.2*AL; Rtm=.2*AR; LFE=0;
d=1/sqrt(2),h=.5;
FL=XL-d*C-d*Ls-h*Ltm; FR=XR-d*C-d*Rs-h*Rtm。
实际参数可按计划范围显式配置，必须记录；残差在参数之后计算。

项目参考D只用于数值校验，不等于Dolby/Logic下混或双耳渲染。
除了null，还要验证C/环境/顶部的非退化分配行为，防止passthrough假通过。
新8轨与旧9轨分目录，不能自动替换旧别名。生成新Logic导入说明。
先不加去相关、真实LFE滤波、语义分轨、DSEE或额外Mono。
交回数值/文件测试和可试听素材；音质仍INCONCLUSIVE。停止在G4。
~~~

## 5. 人工审查：G5

用同一来源、同一时段的矩阵/PAE/Halo 做对照。先旁路处理链辨别算法差异，
再复用一致的 Logic 链；保留原始stem，用监听增益匹配响度。
记录人声稳定、瞬态、环境泄漏、顶部染色、双耳/所用Apple监听结果。
PAE数值PASS但听感差时，保留矩阵日常使用，不让模型靠更多自动处理掩盖问题。

## 6. 审查者放行清单

- 实施范围是否只到当前阶段？是否保持用户文件和现有播放路径？
- 04_LFE 在旧9轨是全频和、新8轨为静音，是否混淆？
- sample rate、SRC drain、起点、长度、WAV header是否经实际文件复读验证？
- 每个算法的声明是否只覆盖正确的参考域？是否冒称Atmos成品或DSEE验证？
- 测试输出是否真实、是否偷偷放宽阈值、自动移位/拟合gain？
- 不确定项是否如实标注？在没有试听时是否误报音质PASS？
- 文件包是否能直接交给用户，且reference不会被误叠加？
- 通过当前阶段后再发送下一段。提交/推送与下一阶段授权分别处理。
