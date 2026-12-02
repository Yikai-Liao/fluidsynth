# 贡献历史与偏好依据

首次完整核对：2026-11-09（UTC+08），上游 master `8210cb1b`。增量历史核对：2026-11-14（UTC+08），上游 master `3ac3b3b4c3e236b0f850b374a3dd36f632341550`；2026-11-16 补核 #1910/#1912 合并与 #1310 反馈；2026-12-02 补读 #1925–#1928 及他人 #1923 的 review，上游 master `5f606c30`。

## 覆盖范围

- 首次完整核对覆盖当时 Yikai-Liao 的全部 21 个 PR：20 merged，1 closed/unmerged；逐个阅读正文、全部 conversation comments、reviews 与 inline comments，核对最终变更规模。
- 11 月 14 日增量补读 #1904/#1905/#1908/#1909/#1910 的正文、conversation comments、reviews 与 inline comments，并重查账户全部 PR 状态：共 26 个，24 merged，1 closed/unmerged，1 open。下列全仓库评论流和 Discussions 数量仍是 11 月 9 日的调查范围，不声称本次重新全量扫描。
- 11 月 16 日仅补读 #1910/#1912 reviews、#1912 正文与 #1310 讨论，并通过 gh 枚举全部本人 PR；未重跑全仓库评论调查。当前排期见 todo README。
- 交叉检查全仓库可见的 6,901 条 issue/PR conversation comments 与 1,149 条 inline review comments，找到本账户 11 条 conversation comments、3 条 inline comments，展开相关完整往返。GitHub involves 搜索漏掉了 #1718，已由评论流补齐；不只依赖搜索索引。
- 枚举全部 216 个公开 Discussions，检查正文、comments、replies；本账户只参与 #1869，相关分页无遗漏。
- 首次调查合计 21 个自己的 PR、3 个他人的 PR（#1718/#1865/#1889）、3 个 issue（#1856/#1866/#1882）和 1 个 Discussion。#1897 另作安全披露背景读取。本账户给出的 review 也纳入检查。
- 不包含不可见的私信、邮件、已删除内容和私有 security advisory。用户偏好来自 fork 原有记录，不冒充本轮获取的完整私人对话。

## 维护者与作者明确说过什么

| 出处 | 原意／短引文 | 可复用判断与边界 |
|---|---|---|
| [derselbst：DLS #1882](https://github.com/FluidSynth/fluidsynth/issues/1882#issuecomment-6426126218) | “only active maintainer and PR reviewer”；先 minimal behavior fixes；约 500 行 changed code 容易消化；大改先 issue/plan；重构前补测试 | 首先优化审核负担。500 行是该讨论的经验上沿，不是全项目硬阈值；内部接口灵活，公开 API 不可破坏 |
| [rsp4jack：DLS #1882](https://github.com/FluidSynth/fluidsynth/issues/1882#issuecomment-6527670251) | 不赞成重写；大 issue 不清楚具体 bug/fix；“issues and PRs that do one thing” | DLS 原作者的直接意见，不等同唯一维护者身份。内存／数值安全与失败处理可从小修开始，不提交笼统 AI 审计包 |
| [derselbst：模式切换 #1865](https://github.com/FluidSynth/fluidsynth/pull/1865#issuecomment-6475336602) | “I don't want to over-complicate this”；统一强制 release 更 comprehensible | 在该行为上明确选择可理解性；不是允许忽略全部 MIDI 规范 |
| [derselbst：OSAL #1718](https://github.com/FluidSynth/fluidsynth/pull/1718#issuecomment-6530924185) | 新增约 1,000 行意味着维护承诺，使用需求反馈不足 | 有性能问题不代表必须接纳整套 OSAL；维护成本与需求证据一起评估 |
| [derselbst：小型 atomic 方案 #1718](https://github.com/FluidSynth/fluidsynth/pull/1718#issuecomment-6544812349) | 聚焦 mixer 的 C++11 lock-less port 有吸引力；说明并行机制的短文档／图可能有帮助 | 不是排斥 C++、内部重构或说明文档；只有确实降低理解成本才加，不强制每个 PR 写设计稿 |
| [derselbst：Linux CI #1870](https://github.com/FluidSynth/fluidsynth/pull/1870#discussion_r4315551462) | 不愿只为装包依赖第三方 community action；更喜欢 apt-get install | 优先项目已有能力，依赖增量要有足够收益；不是所有 action 一律禁止 |
| [derselbst：迁移 #1869](https://github.com/FluidSynth/fluidsynth/discussions/1869#discussioncomment-19041654) | 支持逐平台迁移，不用 *-latest images | 固定 OS 版本；#1874 review 另建议 Android 原生 ARM runner 测试，但用户暂缓依旧有效 |
| [derselbst：SF3 #1856](https://github.com/FluidSynth/fluidsynth/issues/1856#issuecomment-6298139040) | SF3 用户可能内存受限，不希望 runtime sample memory 翻倍；支持小型 aligned float buffer | 优先低内存、无全流 peak scan 的局部转换；用实际约束比较方案 |
| [derselbst：SF3 #1877](https://github.com/FluidSynth/fluidsynth/pull/1877#pullrequestreview-5658663120) | 肯定复用 default loader callbacks；另要求 FLUID_N_ELEMENTS、FLUID_MEMCPY、restrict 与浮点布局检查 | 复用既有设施、解释不变量；#1884 表明还要照顾 x87，不能只验证常见浮点目标 |
| [derselbst：回归音频 #1863](https://github.com/FluidSynth/fluidsynth/pull/1863#issuecomment-6247911952) | 亲自重听 regression 差异后接受修复造成的变化 | 音频修复不是绝对 bit-identical 门槛，要解释和验证差异；不是可以忽略 CI |
| [derselbst：插值 #1867](https://github.com/FluidSynth/fluidsynth/pull/1867#pullrequestreview-5574660115) | “keep off issue 1826 for the moment”；维护者想自己做 | 尊重明确工作归属。2026-11-09 #1894 仍由 derselbst 开放推进，先核对而不是抢做 |
| [derselbst：RMIDI #1889](https://github.com/FluidSynth/fluidsynth/pull/1889#discussion_r4427594958) | 评审中又改 1,100 行，使其必须从头开始 | 评审中控制增量、交代变更，不持续大面积重写 |
| [derselbst：向量化 #1910](https://github.com/FluidSynth/fluidsynth/pull/1910#pullrequestreview-5893812978) | 感谢 Godbolt 示例便于亲自试验；缩小 start_block 类型或提升乘法到 size_t 可使 GCC 向量化，但 MSVC 仍报 reason 1200；“I will buy your pointer-offset trick”，要求补入 PR 描述 | 提供可操作的最小编译示例，解释跨编译器取舍；索引乘法溢出顾虑是其推测，不是已证实根因。类型变更是诊断实验，不是要求采用的实现；认可方案不等于 APPROVED 或已合并 |
| [derselbst：buf 断言 #1910](https://github.com/FluidSynth/fluidsynth/pull/1910#discussion_r4565307518)、[dsp_buf 断言](https://github.com/FluidSynth/fluidsynth/pull/1910#discussion_r4565352933) | 先偏移指针，再检查字节边界对齐；删除第二条冗余断言 | 断言应验证实际用于 SIMD 的指针，不只验证变换前的输入；不以更多重复检查代替正确检查位置 |
| [derselbst：缩容 #1909](https://github.com/FluidSynth/fluidsynth/pull/1909#pullrequestreview-5861837284) | “Nice finding in legacy code!”；合并前稍调测试注释措辞 | 肯定这次旧代码修复；没有给出通用措辞规则，不从这句肯定推导所有宿主场景都优先 |
| [derselbst：limiter #1925](https://github.com/FluidSynth/fluidsynth/pull/1925#pullrequestreview-6109041300) | “it essentially only tests foreign code”，倾向删掉测试；一般不愿替别人的代码打补丁，但上游已知问题数月未修，所以接受 | 测试针对自己的行为；绕过第三方 bug 要说明上游 issue 和未修状态。是一次个案，不是禁止此类补丁或测试 |
| [derselbst：Android CI #1927](https://github.com/FluidSynth/fluidsynth/pull/1927#pullrequestreview-6114605447)、[libc++](https://github.com/FluidSynth/fluidsynth/pull/1927#discussion_r4741184618) | 欢迎 CTest 集成；担心 vcpkg 源码包从镜像消失，但“give the vcpkg approach a try”；不分发 NDK／SDK 自带的库；要求 `::error::`、发布步骤和 cmake／pkg-config 文件 | 外包给工具的构建要兼顾本地可复现和维护成本；libc++ 是明确的长期目标，其余为本 PR 的具体要求 |
| [derselbst：AArch32 #1927](https://github.com/FluidSynth/fluidsynth/pull/1927#discussion_r4742965337)、[cmake](https://github.com/FluidSynth/fluidsynth/pull/1927#discussion_r4741870463)、[上传步骤名](https://github.com/FluidSynth/fluidsynth/pull/1927#discussion_r4742611113) | 给出探测代码；非惯用写法要注释原因；步骤要有名字 | 照用给出的代码；日志要让人一眼看懂 |
| [derselbst：播放器 #1923（rayw-lab 的 PR）](https://github.com/FluidSynth/fluidsynth/pull/1923#discussion_r4739988803)、[栈](https://github.com/FluidSynth/fluidsynth/pull/1923#discussion_r4740020276)、[测试常量](https://github.com/FluidSynth/fluidsynth/pull/1923#discussion_r4740078374)、[FPE](https://github.com/FluidSynth/fluidsynth/pull/1923#discussion_r4758293722) | 不要魔法数字；不在栈上放 1024 字节数组；测试用枚举常量；消除有符号比较警告；FPE 陷阱下的失败要修 | 对他人 PR 的评审，作为风格参考；合并前他用旧 bug 报告里的 MIDI 试听回归 |
| [贡献规范](https://github.com/FluidSynth/fluidsynth/blob/master/CONTRIBUTING.md)、[安全披露反馈 #1897](https://github.com/FluidSynth/fluidsynth/issues/1897#issuecomment-6581824492) | 要动机、可复现问题、诚实披露 AI／最好精确模型；反对未报告便公开 CVE，不会被迫立刻发版 | 人工复核与负责披露是贡献条件；新漏洞按 SECURITY.md 私下报告 |

公开往返也包括这些正向例子：#1856 中我们先比较方案、询问约束再实现；#1879 按评审补齐 CC120 同类入口；#1884 配合维护者分支集成；#1889 给出三个具体简化点，而不是要求整块重写。#1866 的跨轨 merge 建议技术上得到认可，但用户后来决定暂缓，技术成立不等于当前应推进。

## 用户已明确决定（fork 历史记录）

来源：[精简前 README 的固定快照](https://github.com/Yikai-Liao/fluidsynth/blob/490c2114d6bf2f53ed53cd2eef3d300f32b40ea2/README.md)。这是既有用户决定的记录，不是仅从合并历史猜测。

- 2026-10-26：优先音频正确性；播放器控制、排序／seek、heap merge、F35 暂缓；sinc 由维护者处理。
- 2026-10-27：不为凑三个问题或 PR 数量推进边际修复；看真实条件、后果、收益和审核成本。
- 2026-10-28：重复 CC66 因真实 MIDI＋MS Basic 证据提高至下一批优先考虑，但不自动授权开 PR。
- 2026-10-30：新增索引／位图／缓存需普通 MIDI 显著、可重复的端到端收益；同属 CC66 的独立缺陷分别保存和投稿。
- 保留 dev 历史，本地自查完成才整理干净 PR 分支；测试也要最小、贴合既有结构；正文简短、如实披露 AI；DLS 后放，Android 等用户 review，Windows CI 以后再说。
- 2026-11-09 追加：todo 文档精简，不堆分析报告和会话流水；注释贴合邻近代码，不写防御性说明，原注释够用则保留。当前队列只写根 README，历史细节用固定提交回查。
- 2026-11-14 处理 #1910 review：用户要求先翻译与展示拟议改法，确认后落地；实际在原 head 后新增普通修正提交并普通 push。随后明确阶段边界：首次投稿尽量只领先最新上游一个提交，维护者尚未 review 时可以 force push 覆盖整理；维护者做过 review 后，修正追加普通提交，不再 force push。此处是用户的历史管理要求，不归因为维护者偏好。
- 2026-12-02 处理 #1925–#1927 review：用户要求审查时不只看有没有漏，还要看是否最小改动、是否简洁、要向作者说明哪些局限；并先看 diff 链接，确认后才推送和评论。

## 用户 PR 索引（12 月 2 日共 31 个，26 merged、1 closed/unmerged、4 open）

下表合并日期沿用 GitHub 的 UTC 日期，只陈述提交／合并结果和当时反馈，不代表每个历史 head CI 全绿，也不代表已进入同一 release。当前 head、CI 与下一步只维护根 README。

| PR | 内容与结果 | 对后续贡献的启示 |
|---|---|---|
| [#1863](https://github.com/FluidSynth/fluidsynth/pull/1863) | voice 复用 onset gain；merged | 复用已有初始化机制，最小 MIDI 与 PCM 对照；修复可能改变 rendering baseline |
| [#1864](https://github.com/FluidSynth/fluidsynth/pull/1864) | Dattorro tap indexing；merged | 局部小优化可接受；micro 67.3% 不写成全渲染收益 |
| [#1867](https://github.com/FluidSynth/fluidsynth/pull/1867) | 慢 cutoff ramp 系数复用；merged | 披露 fast-math 差异、过滤规则和原始数据；不是后来 W4 展开 |
| [#1868](https://github.com/FluidSynth/fluidsynth/pull/1868) | MIDI realtime parser 状态；merged | 保住 FF reset 例外，针对真正协议边界测试 |
| [#1870](https://github.com/FluidSynth/fluidsynth/pull/1870) | Linux CI 安装／checkout；merged | 按评审撤第三方 apt cache，撤掉不适用于最终版本的旧计时 |
| [#1872](https://github.com/FluidSynth/fluidsynth/pull/1872) | Dattorro 4 ms predelay；merged | 一行单位错误能独立贡献，不必绑重构 |
| [#1873](https://github.com/FluidSynth/fluidsynth/pull/1873) | 固定 runner OS；merged | 从讨论中已同意的最小动作开始 |
| [#1874](https://github.com/FluidSynth/fluidsynth/pull/1874) | Ubuntu 24.04／native ARM；merged | 共用矩阵、保留真实覆盖，提供 fork CI |
| [#1875](https://github.com/FluidSynth/fluidsynth/pull/1875) | Alpine CI 迁移；merged | 一平台一 PR，移除已替换配置 |
| [#1876](https://github.com/FluidSynth/fluidsynth/pull/1876) | macOS CI 迁移；merged | 完整平台主题可以较大；不能把约 500 行视为硬禁令 |
| [#1877](https://github.com/FluidSynth/fluidsynth/pull/1877) | SF3 S16 gain；merged | 先商量性能／内存约束，测真实 full-load，复用 loader 回调 |
| [#1878](https://github.com/FluidSynth/fluidsynth/pull/1878) | silent-loop phase；closed/unmerged | 主动让位已有且覆盖更全的 #1871，不重提 |
| [#1879](https://github.com/FluidSynth/fluidsynth/pull/1879) | Mono All Notes/Sounds Off 清键；merged | 评审提醒后补 CC120，覆盖单／全通道及不受影响通道 |
| [#1880](https://github.com/FluidSynth/fluidsynth/pull/1880) | sostenuto→sustain 转交；merged | 单一踏板问题独立修复，保护两种释放顺序与 Mono |
| [#1881](https://github.com/FluidSynth/fluidsynth/pull/1881) | 拒绝零 tempo；merged | 在解析入口拒坏值，不绑整个 player 改造 |
| [#1884](https://github.com/FluidSynth/fluidsynth/pull/1884) | x87 scalar fallback；merged 至 fix-x87 | 最终经 #1885 进入 master；跨平台修复可配合维护者分支 |
| [#1886](https://github.com/FluidSynth/fluidsynth/pull/1886) | INVALID_NOTE signed-char；merged | 生产一行；局部 Note On 提速、默认完整渲染无明确收益，两者都如实保留 |
| [#1895](https://github.com/FluidSynth/fluidsynth/pull/1895) | worker 首任务竞态；merged | 从性能工作先拆 correctness；维护者把测试命名改为 rvoice_mixer_worker_startup |
| [#1900](https://github.com/FluidSynth/fluidsynth/pull/1900) | SF2 mod destination 收窄前检查；merged 11-06 | 文件边界保留原始信息；维护者另补 linked-mod 检查 |
| [#1901](https://github.com/FluidSynth/fluidsynth/pull/1901) | voice 接纳 modulator 时检查；merged 11-06 | 核心边界覆盖多入口；与 #1900 互补，不以 void setter 拒值 |
| [#1902](https://github.com/FluidSynth/fluidsynth/pull/1902) | mixer std::atomic；merged 11-06 | 可解释的两步迁移；承认 OSAL_posix 更快、稀疏负载噪声和并行求和差异 |
| [#1904](https://github.com/FluidSynth/fluidsynth/pull/1904) | CC66 跨周期 ID 继承；merged 11-09 | “Nice catch, thanks!”；保护同周期正常重弹，独立修复，不把肯定扩展为新规则 |
| [#1905](https://github.com/FluidSynth/fluidsynth/pull/1905) | CC66 只在 off→on 捕获；merged 11-09 | 与 #1904 同日独立合并；保留逐声道旧值与 63/64 边沿回归 |
| [#1908](https://github.com/FluidSynth/fluidsynth/pull/1908) | router 清规则时保留 CC66 release；merged 11-11 | 需宿主清规则条件仍明确披露；复用通用 test_midi_router.c，不与其他 CC66 根因合包 |
| [#1909](https://github.com/FluidSynth/fluidsynth/pull/1909) | 缩容后搜索全部已分配 voice；merged 11-11 | 附 ZMusic／GZDoom 公共 API 复现；维护者小调测试注释，不据此添加笼统注释规范 |
| [#1910](https://github.com/FluidSynth/fluidsynth/pull/1910) | sample-relative mixer indexing；merged 11-13 | 明确认可指针偏移方案，要求补正文技术理由及调整两处断言；追加修正后正式 APPROVED 并合并 |
| [#1912](https://github.com/FluidSynth/fluidsynth/pull/1912) | LFO 更新方向；merged 11-15，关闭 #1310 | 使用旧 issue 的原音源与音频反馈定位，保留方向并覆盖 reset；旧 N15 同根，不重复计数 |
| [#1925](https://github.com/FluidSynth/fluidsynth/pull/1925) | limiter FPE／C++ 异常；open | Solaris 没有 C 版 `isfinite` 声明；维护者认为测试主要测第三方代码，倾向删掉 |
| [#1926](https://github.com/FluidSynth/fluidsynth/pull/1926) | limiter 运行时设置；draft | 依赖 #1925，尚无 review |
| [#1927](https://github.com/FluidSynth/fluidsynth/pull/1927) | Android CI 迁移；open | 不打包 NDK／SDK 自带的库；CI 错误加 `::error::`；上传步骤要有名字；对 vcpkg 有顾虑但愿意试 |
| [#1928](https://github.com/FluidSynth/fluidsynth/pull/1928) | XG／GM2 的 CC0 初值；open | ReinholdH 提到 #1092，已回复 |

由此可推断（不是对方明说的硬规则）：双方最成功的贡献形态是“真实问题 → 聚焦实现 → 小型回归 → 能追溯的证据”，并非“只能修一行”或“只接受 bug、不接受优化”。持续合并聚焦修复说明此前合作有效，不能据此推导下一个 PR 必然会合并。
