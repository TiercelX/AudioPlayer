# Offline upmix status

## Status refresh: 2026-09-13

- v2顶层设计完成：48k、5.1.2八轨、移除DSEE，Logic完成ADM。
- 旋转Wiener为主要候选，掩码为基线，旧矩阵仅对照；尚未选音质默认。
- 置信度、离线两遍、瞬态保护和顶部选择均为待验证设计。
- 采用耳平面以上房间空间意图，明确bed角色与object坐标边界，不做完整球面渲染。
- LFE为用户的全频和信号发送；Logic链待实际核验。
- 无工具实现、生成音频、DSP/构建测试或人工试听结果。

## Current focus

下一切片G0：API/构建核对、两候选完整公式/数值边界/oracle及固定水平分配规格。
本次授权是顶层设计及提交，后续实现需要明确任务。

## Current priority order

1. G0窄规格，G1共用48k缓存/STFT/交付基础。
2. G2短片段分解候选比较，G3离线控制。
3. G4中置/顶部逐项实验，G5实际Logic听感选择。
4. G6选定后全曲生产化。

## Current acceptance bar

遵循[主规格](../dev/offline-upmix-logic-plan.md)第9节。
文件、STFT、分解、项目下混和实际渲染分别记录；数学通过不证明音质。
未人工试听为INCONCLUSIVE，无真实素材先合成包，不擅自取其他任务录音。

## Dated notes

- 2026-09-13：替换主设计与实施交接，增加本tracker和索引。
  文档范围验证采用git diff --check、本地链接/必需章节检查与设计一致性审查。
  不运行播放器构建或DSP测试，不声称已有音频验证；具体公式细化归G0。
