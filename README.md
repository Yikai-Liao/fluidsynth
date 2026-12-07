# FluidSynth fork 待办

更新：2026-12-07（UTC+08）。上游 master 为 [7a1fec66](https://github.com/FluidSynth/fluidsynth/commit/7a1fec66)；最新 release 为 [2.6.3](https://github.com/FluidSynth/fluidsynth/releases/tag/v2.6.3)（11-22 发布）。todo 是独立根历史的文档分支，不合入代码 PR。

## 使用入口

- **贡献方式与双方偏好：** [fluidsynth-contributing skill](.agents/skills/fluidsynth-contributing/SKILL.md)。[依据与全部 PR 索引](.agents/skills/fluidsynth-contributing/references/history.md)只放稳定出处，不重复维护当前队列。
- **全部分支与遗漏候选：** [分支盘点](branch-inventory.md)，逐项记录远端分支（11-16 的 83 个，12-02 增补 10 个），并恢复旧 N01–N21 音频问题的入口；分支存在、历史复现和当前可投稿分别判断。
- **复现材料：** [真实 MIDI 验证](evidence/real-midi-20261030/README.md)，保留原来源、哈希和 94-byte 派生夹具，不含整曲／PCM／私有日志。
- Skill 位于 todo，不会自动出现在代码分支。后续可从 todo worktree 读取；需要全局自动发现时，自行复制完整 skill 目录到 ~/.agents/skills/，再 /reload。这里不改用户全局配置。

## 当前状态

Yikai-Liao 共 **31 个 PR：26 已合并，#1878 关闭未合并（被 #1871 替代，不重提），4 个开放**。#1912 已包含在 2.6.3 中。

| PR | 维护者意见 | 现状与下一步 |
|---|---|---|
| [#1927](https://github.com/FluidSynth/fluidsynth/pull/1927) Android CI 迁移 | 4 条行内意见、总评 4 项要求，对 vcpkg 有顾虑但愿意试（[review](https://github.com/FluidSynth/fluidsynth/pull/1927#pullrequestreview-6114605447)，11-30 UTC） | 12-02 已推送 6e74b500（在 630b200f 上恢复旧 zip 布局、补步骤名、用回维护者的 AArch32 注释）并逐条回复。fork Android 6 个构建／测试 job 通过；发布 job 只在 tag 上运行，未真实跑过。等维护者。 |
| [#1925](https://github.com/FluidSynth/fluidsynth/pull/1925) limiter FPE／异常 | Solaris 编译失败；建议删掉测试 | 12-02 已推送 9352fcec（删测试，只剩一个源文件 +85/−18）并回复。trap-on-fpe 下 check 54/54。等维护者。 |
| [#1926](https://github.com/FluidSynth/fluidsynth/pull/1926) limiter 运行时设置（draft） | 暂无 | 依赖 #1925。12-02 force push 到 6e77be65：生产代码不变，测试改为 C++，check 55/55，fork Solaris 通过；局限已写入正文。 |
| [#1928](https://github.com/FluidSynth/fluidsynth/pull/1928) bank select 初值 | ReinholdH 提到 #1092，11-25 已回复；维护者未 review | CI 无失败项。等待，不催。 |

#1926 的已知局限（Codex 审查，未改）：开关 limiter 会在渲染线程分配／释放内存；开关瞬间可能有爆音；启用失败时设置函数仍返回成功；每次改一项都会重读并入队七项；事件队列满时更新会丢失。主要项已写入 PR 正文。

上游变化：[#1923](https://github.com/FluidSynth/fluidsynth/pull/1923)（rayw-lab）12-01（UTC）合并，按 tick 合并跨轨事件，修复 #1866，也采纳了我们评论里的 heap 建议。因此 fix/dev-player-track-order、perf/dev-midi-track-merge 的主题已由上游完成，不再投稿。fix/dev-midi-tempo-drift、fix/dev-player-control 与它有重叠，恢复前要在新 master 上重新确认。其他开放 PR：#1894（维护者在做 DSP 插值，不要重复投稿）、#1889、#1718、dependabot #1932。

## 当前安排

1. 等维护者对 #1925、#1927 的回复，不催。
2. 等 #1925 合并，再把 #1926 rebase 到 master、转 ready。
3. 以下分支 11-25 已基于 5500b607（2.6.3 标签后一个提交）整理为单提交，fork CI 全绿，尚未开 PR，也未经用户 review：

| 分支 | 主题 |
|---|---|
| fix/exclusive-preset-scope @ 08270066 | N14：换 preset 后旧尾音被误截断 |
| fix/zero-gain-voices @ 8551cd6d | N12：主增益为零时按住的音被裁掉 |
| fix/chorus-level-phase @ 5b403852 | N11：改 chorus level 时相位被重置 |
| fix/cc121-rpn-nrpn @ 150a0f13 | N01：CC121 清掉 RPN／NRPN 参数；N01 原结论是自然素材命中少 |

N14 旧开发版（fix/dev-exclusive-preset-scope @ 5809d164）的真实 MIDI 验证：跨 preset 截断 10 次降为 0，同 preset 截断保留，负控 PCM 逐位相同；见[验证摘要](evidence/exclusive-preset-scope-20261116/results.json)。没有找到投稿准备版重跑这组验证的记录。

4. 以下 5 项为 12-07 对上游 `7a1fec66` 做 CBMC 6.11.0 + Z3 5.5.0 形式化验证后新增的独立单提交分支（均未开 PR，待用户 review；与旧 `F01–F52` 审计无重叠）：

| 分支（含对应 `fix/dev-*`） | head | 主题与验证边界 |
|---|---|---|
| `fix/ct2hz-negative-shift` | `905e98e8` | `fluid_ct2hz_real()` 在 `cents <= -37501`（含 `-CENTS_MAX` / `NaN`）处 `fac = -32` 移位掩码回绕为 0；生产 +8/−5、测试 +5，CBMC 全属性通过 |
| `fix/conv-table-bounds` | `8eed1f18` | `fluid_concave`/`fluid_convex` 先强转 `(int)val` 再判界及 `fluid_cb2amp`/`fluid_pan` 未防 `NaN`；生产 +12/−8、测试 +14，CBMC 四项全过 |
| `fix/midi-varlen-shift` | `0b8146a1` | `fluid_midi_file_read_varlen()` 第 4 续传字节有符号左移 UB；生产 +7/−7 |
| `fix/sffile-listchunk-size` | `e5139405` | `read_listchunk()` 未检 `chunk->size < 4` 即减 4 导致无符号下溢；生产 +6/−0；公开投稿前按最新 `SECURITY.md` 评估 |
| `fix/gen-nrpn-underflow` | `341067b4` | `fluid_gen_scale_nrpn()` 先减 8192 再限幅导致 `INT_MIN` 有符号下溢；生产 +1/−1，CBMC 通过 |

上述 5 分支在 `7a1fec66` 上双向试合并无冲突，组合本机 Apple Clang（ARM64）double／float 的 `check` 各 53/53 通过；远端 CI 与 Solaris／`enable-trap-on-fpe` 尚未跑。同批检出的两项纯内部契约边界（`fluid_ringbuffer` 分配乘法与负 `offset`、`fluid_adsr_env_calc` 哨兵依赖）当前内部调用方均满足前置条件，仅记入 [分支盘点](branch-inventory.md)，不建防御性分支。

5. 性能候选（perf/iir-coeff-double、perf/mixer-gain）仍需在新 master 上重测，旧数字不沿用。其余候选见[完整盘点](branch-inventory.md)。

## 已合并：mixer sample-relative indexing（#1910）

**Improve voice mixer vectorization with sample-relative indexing**；[perf/mixer-contiguous-access](https://github.com/Yikai-Liao/fluidsynth/tree/perf/mixer-contiguous-access) @ [8ac616a2](https://github.com/Yikai-Liao/fluidsynth/commit/8ac616a2c87aada1a318ce3cbf8c5f1dc5a5d0af)。投稿基线为 3ac3b3b4，初始实现 cadc40e6，随后新增一个评审修正提交；没有 amend／rebase／force push，原开发分支未改写。

- **实现：** 将块偏移一次性应用到 source／destination 指针，循环只用相对 sample 下标，不改增益算术。新增聚焦的 test_rvoice_mixer，覆盖非零块偏移、partial／full block、增益变化和混音区间外样本。
- **维护者反馈：** [review 5893812978](https://github.com/FluidSynth/fluidsynth/pull/1910#pullrequestreview-5893812978) 认可指针偏移方案，并要求将 GCC／MSVC 的技术差异写进 PR 描述；两条 inline 意见要求偏移后再检查对齐，并删掉冗余断言。初次状态为 COMMENTED；维护者随后于 11/14 03:15（UTC+08）正式 APPROVED，03:17 合并为 f51e95ff。
- **已完成响应：** 8ac616a2 调整 buf／dsp_buf 的断言位置，删除第二条 dsp_buf 断言；PR 正文已补充类型缩小／提升只解决 GCC、不能解决 MSVC reason 1200 的对照。32 位乘法溢出顾虑仍标为 review 实验提示的可能解释，不写成确定根因。
- **此前测量（初始实现）：** Linux x86-64、i7-10875H、GCC 16.2.1、Release -O3，无 -march=native；三首完整 MIDI／GM_Roland.sf2／44.1 kHz／单合成核，period 64／512，float／double、OpenMP OFF／ON，完整进程耗时下降约 3.46%–16.69%。交错配对与 A/A 对照；Clang 23.1.4、OpenMP OFF、period 64 基本中性（−0.11% 至 +0.36%）。完整表格与 Godbolt 示例见 [PR 正文](https://github.com/FluidSynth/fluidsynth/pull/1910)。MinGW／ARM64／MSVC 只有编译对照，不声称目标平台实测。
- **验证分开记录：** 初始实现 GCC／Clang × float／double 的 check 各 53/53，24 组完整 MIDI PCM 与上游逐位相同，GCC 两种精度的四项定向测试通过 ASan+UBSan。11 月 14 日投稿阶段的评审修正后，另跑 GCC Debug、OpenMP ON、float／double 各 check 53/53，断言启用；该次没有重跑全性能／PCM／sanitizer 矩阵；本轮仅核对记录，未重跑测试。
- **远端 CI 终态（head 8ac616a2）：** 63 SUCCESS、2 FAILURE、4 SKIPPED；失败为 sonarcloud 和 mingw32 cpp11。mingw32 失败在 Setup MSYS2，未执行项目 Configure／Build／Test；SonarCloud 失败原因本轮未判定。不再等待此 head 的 CI，不记为全绿。上游后来以 [a24ded4a](https://github.com/FluidSynth/fluidsynth/commit/a24ded4aa4282cc279b3df40d861751fb51ab851) 移除了失败的 mingw32 job，不自动重启 Windows CI 整理。

## 已合并：LFO 更新方向（#1912／旧 N15）

[Preserve LFO direction during frequency updates](https://github.com/FluidSynth/fluidsynth/pull/1912)，fix/lfo-frequency-direction 与 dev @ 07bd2b54；基线 f51e95ff。连续 CC1 更新会使下降中的 LFO 反复转向；保留 increment 的符号，并在 voice reset 时清零。共享 setter 覆盖 vibrato／modulation LFO。维护者 11/15 20:30 APPROVED，20:32 合并为 8f0d65a3（UTC+08），#1310 已关闭。

- 原 issue 的 SoundFont 和连续 CC1 音频示例已用于对照；旧 N15 与此为同一根因，不再留作待修项目。evidence/lfo-frequency-1310 @ 787f0d82 保存图表材料。
- PR 记录的 GCC／Clang × float／double Debug check 各 54/54；回归覆盖双向更新与下降后 reset，旧实现和分别撤销两处修复均失败。这是投稿时验证，本轮未重跑。
- head 07bd2b54 的远端 CI 终态为 60 SUCCESS、3 FAILURE、5 SKIPPED。失败为 sonarcloud、macos-26 MacPorts 和 mingw32 cpp11；MacPorts 失败位于 Build and test the universal SDK，原因未进一步判定，不归为本补丁故障或依赖故障。

## 本轮已合并

| PR | 结果与保留的边界 |
|---|---|
| [#1904](https://github.com/FluidSynth/fluidsynth/pull/1904)：CC66 跨周期旧 voice ID | 11/9 merged（c13970d7）；历史 Two of Us.1.mid＋GeneralUser GS／TimGM6mb 的默认 Poly 复现，回归同时保护同周期正常重弹。fix/sostenuto-cycle @ 03e5f8f2、原 dev @ a492c976 保留 |
| [#1905](https://github.com/FluidSynth/fluidsynth/pull/1905)：重复 CC66 高值错误重捕新音 | 11/9 merged（ad99f3cb）；只在 off→on 捕获，global-controller 使用各接收通道旧值。fix/sostenuto-repeat @ 945242a5、原 dev @ 58a97453 保留；与 #1904 独立且双向试合并无冲突 |
| [#1908](https://github.com/FluidSynth/fluidsynth/pull/1908)：router 清规则后保留 CC66 release | 11/12 merged（UTC 11/11；4330622f）；需要宿主在踏板按下时清规则，不称原生 EOF 永久挂音。既有 CC64 与 CC66 都覆盖 63/64 阈值及 release 后移除规则；GCC double／float、Clang double 的 Debug check 各 52/52。fix/router-sostenuto-release @ 32496159、原 dev @ 575c0376 保留 |
| [#1909](https://github.com/FluidSynth/fluidsynth/pull/1909)：缩容后匹配 finished voice | 11/12 merged（UTC 11/11；3ac3b3b4）；搜索已分配槽位，不只查新 polyphony 范围。ZMusic 公共 API 复现：64 个 active voice 时从 128 缩到 16，note-off＋渲染后原版残留 48，修复归零；不称可听挂音。维护者稍调测试注释。fix/polyphony-finished-voice @ bdbb67d5 为最终 head；旧 fix/shrink-finished-voices @ 4ef1802a、dev @ e18868ca 保留，不再另投 |

#1904/#1905 当时 GCC Debug float／double、Clang Debug double 各 check 51/51，组合 GCC double 51/51，反例均能抓住旧问题；完整原曲新基线 PCM／sanitizer 未重测。更详细的准备条件、工具链与旧 CI 快照见 [11 月 9 日记录](https://github.com/Yikai-Liao/fluidsynth/blob/a4b8f1a9534923a3cd4c6f4cd38b5c7b00a394b8/README.md)，不再保留其已失效的待投稿状态。

## 未投稿的性能后备

- **perf/mixer-stable-amp @ ea8e842e：** 8210cb1b 上的旧单提交，生产 +10/−1；当时 GCC／Clang × float／double 的 Release check 各 51/51，12 组完整 MIDI PCM 及声像／增益补测一致，GCC double 三曲完整进程耗时下降约 1.8%–3.0%，float 多数未建立稳定收益，见[该版本测量与原始数据](evidence/mixer-stable-amp-20261109/README.md)。原 dev 历史及后续 perf/mixer-gain 实验保留，均未开独立 PR。#1910 处理的是访问下标，不把旧稳定增益分支或组合栈收益归到它；若后续再推进，先在新的基线独立评估边际收益与差异。
- **IIR／reverb 后备：** perf/iir-coeff-double 历史 909.mid 渲染循环约降 4.1%，仍需当前编译器、多曲目及 fast-math 误差复测；IIR W4 维持原暂缓安排；reverb-delay-size 的历史整曲置信区间跨 1。旧数字不视为本次当前结果。

## 下一项与暂缓队列

| 主题／分支 | 条件、状态与取舍 |
|---|---|
| N14、perf/iir-coeff-double、perf/mixer-gain | 见上方当前安排与分支盘点；#1910/#1912 已合并，不再作为阻塞项 |
| fix/dev-mono-cc123-sustain @ d0b0510e | 需显式 Mono＋note-cut=2；默认 Poly 负控不变，后放 |
| fix/dev-reverb-reset-history @ e33ce9f6、fix/dev-lexverb-zero-room-reset @ f61728df | 非默认引擎／设置，真实路径差异很小，无听感验证，后放 |
| perf/iir-stable-block @ 707b52d6 | 统一 float/double W4，生产 +39/−5；不是已合并 #1867。MPFR 与 micro 历史验证保留，最终最小回归、PCM、普通 MIDI 端到端收益仍需复核；与 perf/iir-steady-loop 同区域方案择一，不自动恢复投稿 |
| perf/mixer-stable-amp @ ea8e842e、perf/mixer-gain | 未投稿的后备实验；上述数字仅适用于原基线，不沿用为 #1910 之后的独立收益；先在 #1910 后测独立边际收益 |
| perf/interp-buffer-steps、perf/interp-tap-window；perf/sinc-* | 历史实验保留；插值已有维护者 #1894，sinc 由维护者处理，先不 review／投稿 |
| perf/iir-coeff-double、perf/iir-steady-loop、perf/reverb-delay-size、perf/reverb-idle-skip、perf/chorus-idle-skip | fork 性能实验，旧组合结果不作为当前独立收益；idle-skip 要保留引擎相位、DC 偏置与尾音约束 |
| perf/dev-channel-voice-index、perf/dev-exclusive-*、perf/dev-finished-voice-owner*、perf/dev-mixer-finished-index、perf/dev-lowest-free-voice、perf/dev-same-key-event-batch | 保留索引／位图／owner／批处理实验；需普通 MIDI 显著可重复端到端收益，不用 Black MIDI 或局部扫描次数替代；exclusive standalone 另有每 synth 8 KiB 成本 |
| fix/dev-breath-sync-reset、fix/dev-fixed-velocity-zero、fix/dev-initial-rate-iir-table | 特殊启用条件／音色或 JACK 启动换率；继续低优先级，不因改动小排到前面 |
| fix/dev-player-control、F35 | 用户明确暂缓；跨轨排序已由上游 #1923 完成 |
| refactor/dev-dls-boundaries、refactor/dev-dls-boundaries-minimal | 两版与完整历史都保留；按 #1882 意见后放，不把 13 个审计条目直接排成 13 个 PR |
| ci/dev-android-developer-probe | 独立 probe，暂不推进；迁移本身见 #1927 |
| ci/dev-windows-build | 用户决定以后再说，先接受现有 CI 速度 |

此前被一行概括的并发初始化、MIDI 边界、短循环、采样 guard-frame、资源释放，以及完全漏列的 fix/dev-midi-tempo-drift，现均逐分支列入[盘点](branch-inventory.md)。tempo drift 与暂停／排序不同，但仍涉及播放器时钟和 tempo API；恢复前单独决定范围，不自动解除播放器暂缓。F13/F14/F18/F30/F39 等旧内存安全发现须按当前源码重查，旧 ASan 报告不是本次重现；F12 两个边界修复已由 #1900/#1901 合并；SDL3 的 #1893 只覆盖部分问题，不能整包勾完。安全问题按最新 SECURITY.md 处理。

用户记得“约一秒的声音／效果偏移”仍未定位，明确不是 #1872 的 4 ms predelay；不得用近似问题替代。

## 实验停止与文档约定

- 相位增量缓存未在代表性 MIDI 减少目标转换调用，unity-gain 分支普通 MIDI 回退；ADSR 快路径／布局、预取、双位置 tap shift 等无可靠端到端收益，暂不重启。worker 缓冲清零的早期 20% 含测量污染，修正约 5%；不足以单独支撑复杂缓冲协议。
- 历史组合栈结果、旧 CI、精度实验和原有审计都可在下方固定快照回查，不复制成新的当前结果。已保存分支不等于已完成 review、rebase 或授权投稿。
- 当前安排维护本 README；完整分支覆盖和未排期雷达维护 branch-inventory.md；稳定贡献判断维护 skill；具体证据放一个专题目录。每项只记结论、条件、版本与下一步，不再按会话追加流水。

## 历史回查（不丢证据，不在当前队列重复展开）

以下均固定在本次精简前的 todo 提交 [490c2114](https://github.com/Yikai-Liao/fluidsynth/tree/490c2114d6bf2f53ed53cd2eef3d300f32b40ea2)：

- [旧 README：用户决定、完整分支／F/N 审计索引、精度与 CI](https://github.com/Yikai-Liao/fluidsynth/blob/490c2114d6bf2f53ed53cd2eef3d300f32b40ea2/README.md)
- [旧 progress：原始性能测量与拒绝实验](https://github.com/Yikai-Liao/fluidsynth/blob/490c2114d6bf2f53ed53cd2eef3d300f32b40ea2/progress.md)；[旧 perf-inventory：逐模块分支／提交及栈依赖](https://github.com/Yikai-Liao/fluidsynth/blob/490c2114d6bf2f53ed53cd2eef3d300f32b40ea2/perf-inventory.md)
- [旧 COMPLETED：2.6.2 发布包含关系及历史验证](https://github.com/Yikai-Liao/fluidsynth/blob/490c2114d6bf2f53ed53cd2eef3d300f32b40ea2/COMPLETED.md)；其中 #1900/#1901/#1902 当时仍开放，不作当前状态使用。
- [archive/previous-work](https://github.com/Yikai-Liao/fluidsynth/tree/archive/previous-work) 保留 100 个旧分支名、head 映射及提交历史；恢复时从原 SHA 新建 dev 分支，不重建日期命名。
