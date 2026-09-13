# 离线上混 v2 实施交接

日期：2026-09-13。配套[主规格](offline-upmix-logic-plan.md)与[tracker](../bug/offline-upmix-status.md)。
本次仅设计与提交；以下为后续任务模板，不表示实现已授权或已完成。
初版96k/DSEE、旧九轨优先完整交付及固定掩码主算法交接已被取代。

## 通用要求

读AGENTS.md、agent-workflow.md、主规格及tracker，检查git status并保留已有修改。
每次仅完成明确授权切片；先列修改路径和验收。
实现限tools/offline-upmix/、opt-in根CMake接线、定向脚本与状态文档。
生产播放器、现有Atmos/JOC/BRIR、DSEE-Capture、音乐库及旧工程不改。
使用现有Qt/libav/FFT，不下载依赖。声道固定48k八轨，reference独立不叠加。
LFE为全频和信号发送，不能偷换成静音；Logic滤波/增益另验。
采用上半房间空间意图，bed固定角色；不实现完整球面或擅自写object坐标。
交回diff、真实命令/退出码、报告绝对路径、分层结果、未验证项与git状态。
按仓库完成协议更新状态并提交/推送，用户明确禁止时遵从；完成一阶段不自动授权下一阶段。

## 第一次：G0 窄设计

~~~text
只完成offline-upmix v2 G0。
核对Qt/libav/FFT/构建与测试入口，不全仓重新调研。
在docs/dev/补充coherence-mask-v1及rotated-wiener-v1窄算法规格：
完整公式与来源、协方差实/复数边界、旋转/反旋转、正则化、
mono/rank-one/静音极限、参数版本、独立oracle。
定义共用STFT和固定水平分配/D；不加C/顶部效果。
明确项目上半房间图示坐标不同于Dolby/Logic/ADM原始坐标，
固定bed角色不需要实现object panner。
列出具体实现切片与验收，更新tracker，文档审查后停止。
~~~

## G1：共用基础

可拆decoder/cache与STFT/export两片，分别授权。
~~~text
独立两声道WAV解码，一次SRC到48k，私有canonical磁盘缓存。
实现已审查STFT旁路、writer、manifest v2/schema、partial/COMPLETE及定向测试。
正确drain、帧数、RIFF和取消；不缓存整曲PCM/复频谱到内存。
旧矩阵只是小型对照preset。八轨旁路必须标诊断，不能宣称上混完成。
复读音频验证时间轴/hash/误差，给出合成包与真实命令。
修改根构建则跑run-tests.ps1与validate-all.ps1，完成当前切片后停止。
~~~

## G2：分解候选

~~~text
按G0规格分别实现A/B，保持P+A=X、有限值和状态边界。
同前端/同水平分配，C/顶部关闭，LFE按发送公式。
测试已知干声+环境、两个同时偏置干声、时差、mono/反相/病态输入，
报告泄漏/失真/模型失配而不只null。
用户指定源时导出同区间20–30秒比较包；否则合成包并记录真实音乐未完成，
请求明确源路径，不擅自搜索歌曲。仍八轨同角色，不加顶部效果或算法自动切换。
~~~

## G3：离线控制

~~~text
固定候选，先定义q公式、控制记录、平滑/边界/lookahead与版本。
实施第一遍分析缓存和第二遍渲染，仅decode/SRC一次；内存有界。
比较逐帧/离线控制，再单独瞬态保护；非有限值不得伪装为低置信度。
测试静止声像、真实运动、起音前扩散/结束抽动、chunk一致、缓存容量和各遍取消。
~~~

## G4/G5：5.1.2 与试听

~~~text
固定分解和控制，先C关闭/保守开启，再顶部关闭/直接发送/去相关；
高通独立。事先定义声道预算/D/exact域/延迟尾部。
不以高频等同高度，不固定RFR或顶部能量强制目标。
Logic48k/7.1.2 bed逐轨核验，后环绕额外一对空白，记录LFE链与监听版本。
原stereo/候选/Halo/旧矩阵先无插件再用户链，匹配监听副本响度并盲标重复；
2.0和所用双耳分别评价。未试听不代签PASS，未选定保持研究状态。
~~~

## G6：生产化

选定算法后完成全曲性能/磁盘容量/有界内存、进度取消、disk-full/RIFF/损坏输入、
profile冻结及导入说明。按仓库回归和完成协议提交。UI和其他codec另开任务。
