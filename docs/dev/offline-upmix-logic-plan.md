# 离线 stereo → 5.1.2 顶层设计

日期：2026-09-13。版本：v2。状态：**设计完成；工具、算法与试听尚未实施验收。**
本版取代初版“先完整交付旧九轨，再实现固定 PAE 掩码”的路线。
执行边界见 [实施交接](offline-upmix-implementation-handoff.md)，
状态见 [offline-upmix-status](../bug/offline-upmix-status.md)。

## 1. 产品决策

输入用户明确指定的 stereo，输出可导入 Logic 的同步八轨素材，保持音色、前方声像与瞬态，
提供可控的环绕包围感和顶部空间。用户在 Logic 完成插件处理、监听及最终 ADM BWF 导出。

- canonical PCM、素材与新 Logic 模板固定 48 kHz；移除 DSEE 接入和来源/顺序实验。
- 固定八轨 L/R/C/LFE/Ls/Rs/Ltm/Rtm，split mono IEEE float32 WAV。
- 独立离线 C++ 工具，复用 Qt Core/libav；保持生产播放 worker、设备与线程架构。
- 旋转 Wiener PAD 为主要候选，相干度掩码为轻量基线；通过比较才选默认。
- 旧九轨矩阵仅小型对照 preset，不再单独安排旧模板优化或完整产品验收阶段。
- 第一份音质交付为可比较的短试听包，选定方案后生产化。
- 不引入 AI 音轨分离、插件宿主、自动编辑 Logic、内置双耳或 ADM/JOC 编码。

普通 stereo 无法唯一恢复原始声源、前后和高度。本设计扩展空间，不承诺还原原始 Atmos。
用户参与听感选择；算法选择、规格、实现与验证由实施者负责。

## 2. 总体架构

~~~text
指定 stereo WAV
 → 独立解码 + 必要的一次 SRC
 → 48 kHz canonical 磁盘缓存
 → 第一遍：时频特征、候选分解统计、置信度
 → 控制记录平滑（可使用未来上下文）
 → 第二遍：分解 → 置信度约束 → 声道分配 → 可选效果
 → 八轨 + 独立 reference + manifest/validation + Logic 导入说明
 → Logic 48k / Dolby renderer 监听与最终 ADM
~~~

| 层 | 负责 | 边界 |
|---|---|---|
| 输入/时间轴 | decoder/SRC drain、缓存、计数/hash | 不自动 downmix 或增强音色 |
| 分解 | PL/PR/AL/AR、方向/相位、适合程度 | 不直接指定扬声器位置 |
| 控制 | 置信度、时间连续性、瞬态保护、移动量 | 不强制每个频点进新声道 |
| 分配 | 前方、C、环绕、顶部与残差账本 | 不假设自定义 D 等于 Dolby 渲染 |
| 效果 | 可旁路顶部滤波/去相关，延迟与尾部 | 不隐式改变原信号或 exact 承诺 |
| 交付/评价 | 同步文件、复读、数值与试听证据 | 不以文件存在代表音质通过 |

LFE 从 canonical 独立派生，不参与 P/A 分解或环境分配预算。

## 3. Dolby 上半空间、声道与路由

采用用户所说的“半立方体”作为上半空间的直观描述：耳平面以上的房间形体，
具有左右、前后与高度维度。实现采用明确的房间笛卡尔概念，不把音频映射到完整球面、
听者下方或球面顶点，也不从 UI 外形推断 Dolby 内部增益算法。

首版仅生成固定 bed 素材，不实现通用对象 panner。内部角色位置与声像宽度是分配意图，
不是 ADM object 坐标。为便于图示可定义本项目坐标 x∈[-1,1] 左→右、
y∈[0,1] 前→后、z∈[0,1] 耳平面→顶部；这是项目约定，**不是 Dolby/Logic/ADM 的原始坐标格式**。
未来对象输出须单独定义轴向/范围/原点转换并核对目标 API，不能直接复用这些数值。
LFE 无方向坐标。房间真实米制尺寸和扬声器安装高度也不等于此归一化图示。

| 文件 | logical_id | 内容及空间意图 |
|---|---|---|
| 01_L.wav | front_left | 前方左，保留原主声/不确定内容及部分环境 |
| 02_R.wav | front_right | 前方右，保留原主声/不确定内容及部分环境 |
| 03_C.wav | center | 前方中央的可信成分，不称独立人声 |
| 04_LFE.wav | lfe_send | 0.5*(xL+xR)，fullband_lfe_send_source |
| 05_Ls.wav | surround_left | 耳平面左环绕，获准迁移的环境 |
| 06_Rs.wav | surround_right | 耳平面右环绕，获准迁移的环境 |
| 07_Ltm.wav | top_middle_left | 上方左，独立选择/控制的环境发送 |
| 08_Rtm.wav | top_middle_right | 上方右，独立选择/控制的环境发送 |

5.1.2 的两条顶部表达左右上方覆盖，不能独立编码顶部前后运动或精确三维轨迹。
不因采用房间坐标就额外生成高度前后四轨，也不恢复旧版重复水平环绕。

Logic 新建48k模板，以7.1.2 bed承载八个角色，额外后环绕一对保持空白。
实际标签、panner设置及发送增益必须逐轨solo核验并记录，不能凭文件序号直接替换旧九轨。
Ltm/Rtm由最终renderer适配监听布局；不自行复制到四个顶部再当作本包结果。
对象路由若另做实验，须单列配置，不能与bed配置混作同一基线。

LFE遵循用户的全频和信号发送习惯。送入LFE并不单独证明滤波/增益行为，
Logic导入验收记录实际链；项目下混中LFE权重为零。
保留原96k工程；reference独立静音，只用于切换，不叠加。
复制合适插件设置，不复制别曲自动化、Tempo/Flex；先旁路Ozone再验证实际链。

## 4. 分解候选及数值规格

A：coherence-mask-v1。以时间平均的2×2复协方差计算相干度、能量平衡和实部相关性，
生成保守环境掩码，保持P=X-A。不使用单个时频点归一化互谱冒充统计相干度。
初版公式可从git历史恢复作基线，但不继承其空间分配参数为默认。

B：rotated-wiener-v1。以Paulus/Torcoli 2022旋转与MMSE方法为参考，估计PL/PR/AL/AR，
保持原左右声像。不能声称自动解决时差、多声源重叠或相位复杂输入。
G0必须给出逐式来源、协方差实/复数约定、旋转/反旋转、正则化、极限情形、oracle。
不能直接在mono/rank-one输入使用分母为零的闭式公式；偏离论文的处理须版本化。

比较A/B时固定STFT、区间和分配器。论文原始窗口配置如另行复现，单列实验。
先验证P+A=X、有限值、连续状态，再测已知源泄漏和失真。
Kraft方向分解、ASE/APES、学习空间参数为后备研究；由具体失败证据触发，
首轮不实现全部论文，不在曲中自动切换两个算法。

## 5. 置信度、前方保护与空间分配

低相关不等于环境；高相关不等于中央。分析方向稳定性、电平差、相位、
模型适合程度及瞬态，生成连续控制。无法可靠判断时减少迁移，保留原前方关系。

~~~text
P_hat + A_hat = X
q ∈ [0,1]                   # 环境迁移置信度
A_eligible = q * A_hat
F_retained = X - A_eligible
F_retained + A_eligible = X
~~~

“不确定”是控制状态，不另承诺分离出一条独立音源。q=1也不要求全部环境送出。
有限的低置信度与数据异常分开：NaN/Inf、时间轴/缓存损坏必须FAIL，不能伪装为回退。
G3实施前冻结q公式、初始化、频率/时间平滑和参数版本。

- C独立模块：在主声中依据中央置信度提取；先比较关闭/保守开启。
  3/6 dB门限仅历史讨论建议，不作为已验证标准。
- 环绕接收获准迁移的环境，保留可调前方环境；报告实际rear/front，
  不自动增益追逐固定RFR或论文偏好中位数。
- 顶部优先持续、弥散、方向不明确内容的设想需验证。持续声不必然是混响，
  高频不等于高度；不因顶部空白就补声。
- 环绕与顶部允许共享成分，显式区分移动和复制。幅度比例不等于能量比例；
  不能用系数和为一宣称总声学能量守恒。
- 顶部先比较关闭/低电平直接发送，再同发送量下比较去相关；高通独立实验。
  不预定固定截止频率、延时或顶部能量百分比为默认。
- 瞬态保护试验通过控制迁移/去相关量保留起音，不对原PCM自动压缩。
  不把起音之后的全部内容判断为混响。

纯增益分配先生成辅助声道，再根据显式项目下混D计算前方残差。
负系数本身不是错误；检查前方单独音色及实际渲染影响。
加入滤波/去相关前，明确选择处理后辅助信号参与残差补偿，
还是取消该输出的exact承诺并报告下混误差。前者可能改变前方音色；
不得沿用旧exact标记。分解守恒、分配校验、实际渲染是三层验收。

## 6. 离线两遍与有界资源

这是项目待验证提案，须保留逐帧控制对照。

1. decode/SRC一次，流式写任务私有canonical缓存，记录帧数和hash。
2. 第一遍按固定hop写磁盘特征/控制记录，不保存整曲复频谱到内存。
3. 用有界窗口或磁盘正反遍历平滑，明确lookahead和曲首尾规则。
4. 第二遍重读canonical、重算谱，按已固定控制渲染；候选状态确定性重现。
5. 各阶段可取消并报告进度；缓存不跨任务复用、不隐式续跑。

内存随窗口/通道/chunk变化，不随曲长线性增长；临时磁盘可随时长增长，
预估容量并检查每次写入。缓存位于本任务私有目录，发布包不含可误导入的缓存。
清理仅操作已验证的本任务路径；失败/取消保留partial。
测试提前扩散、起音后抽动、静止声像抖动及真实运动被抹平；
更长平滑时间不是通用修复。

## 7. 音频与文件契约

- 首版仅明确两声道WAV：PCM16/24/32、float32；输入率44.1/48/96/176.4/192k。
  多声道、空音频、损坏数据及非有限值拒绝，不自动downmix或扫描库。
- libav独立decode loop，decoder flush和swresample drain正确；目标固定48000。
  同率不重复SRC，无source/96k输出开关。
- canonical为实际解码/SRC输出；记录源率、源帧数、canonical帧数、首PTS/区间。
  原首尾静音保留，各轨同起点，不独立裁切、对齐或跨率逐样本比较。
- 共用STFT初始配置：48k/N2048/H512/periodic Hann，前后补N零。
  inverse恰好一次1/N，同窗OLA，double累加并除sum(w*w)，统一裁回canonical；
  裁后分母>1e-12；固定hop原点跨chunk，维护Hermitian对称。
  现有Radix2Fft inverse已归一化，含可变工作区，实例不跨线程共享。
- 基础输出与reference等长；STFT padding不是效果尾巴。
  有尾巴的效果先定义有界长度、全包统一补零/reference与延迟补偿，
  未定义不得进入发布profile。
- IEEE float32 LE WAV，正确fmt/fact/data/RIFF字段，64位内部计数；
  RIFF上限检查整个块，预检并逐次追加检查，RF64后置。
- 超过±1保留并报告peak/over-unity；不削波、逐轨normalize或自动limiter。
  显式linked global gain同样作用reference与全部stems，记录增益和指标。
- finalize后独立复读header/帧数/hash；不自动找lag或拟合gain通过基础null。

## 8. 输出、schema与事务

~~~text
track-upmix-<runId>/
  stems/01_L.wav … 08_Rtm.wav
  reference/stereo_reference.wav
  manifest.json
  validation.json
  logic-import.md
  COMPLETE
~~~

用户指定输出父目录，唯一.partial-runId写入；失败/取消无COMPLETE，保留现场。
成功关闭/回填WAV、复读验证、写报告，同卷改名为唯一最终目录，再最后写COMPLETE。
rename/marker失败返回非零，不覆盖已有目录；失败报告尽力写出，不隐藏原错误。
退出码：0文件/数值完成；2参数/输入；3解码/SRC；4DSP/验证；5文件/事务；130取消。
exit 0不代表试听PASS。

计划schema为audioplayer.offline-upmix.v2；G1交付JSON schema与有效示例。
必须记录源路径/hash、canonical格式/hash/帧数、实际SRC/库配置、build revision/dirty、
runId、实验/基线ID、分解/控制/分配/效果各版本、完整参数hash、seed、延迟/尾部、
D矩阵及exact适用域、目标bed角色映射；删除DSEE专用字段。
每轨及reference记录角色/语义、路径、格式/率/帧数/hash、peak/RMS、over-unity/nonfinite。
reference独立目录且additive=false；八轨恰好八项，旧矩阵独立九轨profile和目录。

分层记录文件、STFT、分解、项目下混、Logic映射与试听结果。
NOT_RUN表示尚未执行；执行后PASS/FAIL/INCONCLUSIVE，附reason/evidence。
人工未完成时listening=INCONCLUSIVE，数值/文件合格的实验包仍可发布。

## 9. 验收与试听设计

| 层 | 必需检查 |
|---|---|
| WAV/SRC | 各格式、同率及44.1/96/176.4/192→48、drain、声道身份、损坏拒绝 |
| STFT | 首末脉冲、1/N−1/N/N+1帧、非整hop、静音、随机、跨chunk |
| 分解 | P+A守恒、mono/硬单边/反相/rank-one/近静音、无病态放大 |
| 已知源 | 干声+环境、两个偏置同时干声，leakage/distortion/interference，失配单列 |
| 控制 | 声像扫描、0.2–2ms时差、mono↔wide、相位变化、段落/起音变化 |
| 分配/效果 | 零参数/非零迁移、C和顶部行为、seed、延迟尾部、前方残差影响 |
| 实际render | Logic 2.0与所用双耳分别验证，版本/路由/增益/峰值/听感 |
| 生产运行 | chunk、1分钟/全曲、内存有界、进度取消、disk-full/RIFF/截断 |

归一化峰值≤1基础输入，STFT/P+A/适用域D*stems：max abs≤1e-5，
relative RMS≤−90dB；reference RMS<1e-8改用绝对误差。静音精确零。
257/4096/65536 chunk同binary/参数优先音频hash相同，否则max abs≤1e-7并解释。
旧矩阵独立标量oracle max abs≤2e-7；不能调阈值换PASS。
音乐失配场景不设伪造“完美分离”线，数学通过不证明音质。

真实素材同源20–30秒，覆盖人声、偏置主奏、密集混音、宽混响/现场与瞬态。
1. A/B分解：共用前端和固定水平分配，C/顶部/效果关闭。
2. 固定候选：逐帧vs离线控制，再单独瞬态保护。
3. 固定前两层：C关闭/开启，顶部关闭/直接发送/去相关，高通独立。
4. 完整候选vs原stereo/旧矩阵/已有Halo，先无插件再用户链。

盲标、重复试听；匹配监听副本响度，保留原stems，记录方法、增益、LUFS/峰值。
报告定位、音色、瞬态、包围感、顶部收益、疲劳感及伪影时间戳。
缺素材时先合成包，真实音乐未完成，不擅自取别的任务录音。
没有稳定收益则保持研究状态，不宣布某算法或旧矩阵为日常默认。

## 10. 阶段、实现路径与授权

| 阶段 | 交付/停止边界 |
|---|---|
| G0 | API/构建核对、两候选完整窄算法规格、病态边界、oracle和水平分配定义 |
| G1 | 48k缓存、STFT旁路、writer/schema/事务/定向测试；旧矩阵仅小preset |
| G2 | A/B已知源与短试听包，固定水平分配；不加顶部效果 |
| G3 | 离线特征/控制缓存、置信度和连续性；独立瞬态保护实验 |
| G4 | C与顶部逐项实验、八轨交付和LFE既定发送 |
| G5 | Logic受控试听、所选版本参数及失败例；人工音质不代签 |
| G6 | 全曲容量/性能/异常/取消、冻结profile及导入说明；UI另任务 |

G2即可试听，G1保证流式基础，G6补全压力验证，不先实现整曲内存原型。
本次授权是设计及提交，后续实现需要明确任务；每次只完成授权切片。

拟议tools/offline-upmix/按decoder/cache、stft、analysis/decomposition、control、
routing/effects、writer/manifest/job分责。opt-in OfflineUpmix/OfflineUpmixTests，
新增scripts/run-offline-upmix-tests.ps1；根CMake仅必要接线，不下载依赖或改全局FFmpeg。
复用radix2-fft.*，仅参考i0p-offline-output.cpp的WAV写法，不引入BRIR类。
路径/命令为计划，尚未实现。改根构建后按run-tests.ps1及validate-all.ps1回归。

## 11. 来源与结论范围

- [Paulus/Torcoli 2022](https://eurasip.org/Proceedings/Eusipco/Eusipco2022/pdfs/0000299.pdf)：旋转/MMSE候选；四声道试听不能验证本项目C和顶部。
- [Kraft/Zölzer 2015](https://www.dafx.de/paper-archive/2015/DAFx-15_submission_9.pdf)：频带方向分解，幅度声像与局部主声占优假设。
- [Uhle/Habets 2015](https://publica.fraunhofer.de/entities/publication/e399ce60-ccfe-41c2-af69-59f76c24ae04)：本轮摘要支持空间线索失真取舍，未作为完整公式依据。
- [ASE 2015](https://dr.ntu.edu.sg/server/api/core/bitstreams/ed9d4908-27ab-47ad-8297-3efa2d65ecdf/content)：方法概要，强环境后备；模型假设须核验。
- [Turner/Murphy 2024](https://www.dafx.de/paper-archive/2024/papers/DAFx24_paper_82.pdf)：学习空间参数后备；训练域/模型可用性未验证。
- [Dolby内容创作](https://professional.dolby.com/content-creation/Dolby-Atmos-for-content-creators/)：bed与XYZ对象元数据分开。
- [Dolby Renderer指南](https://professional.dolby.com/siteassets/content-creation/dolby-atmos/dolby_atmos_renderer_guide.pdf)：房间视图参考；此为旧版文档，未来API接入须核对目标版本。
- [Logic Atmos工程](https://support.apple.com/guide/logicpro/create-a-spatial-audio-dolby-atmos-project-lgcp47c1ef2c/mac)：bed、48k和监听；实际链待验证。
- [Halo](https://nugenaudio.com/haloupmix/)：已有外部参照，厂商描述不等于本次质量排名。
- [Voicemeeter手册](https://vb-audio.com/Voicemeeter/VoicemeeterBanana_UserManual.pdf)：旧矩阵参考，L/R原样、C=.2(L+R)、LFE=.5(L+R)、侧/后左=.7(L−R)、侧/后右=.7(R−L)、旧Mono=LFE。非完整录制链等价。

离线置信度、瞬态保护、顶部内容选择为本项目待验证想法，未宣称优于现有插件。
