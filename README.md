# iidx-soundmix

[简体中文](#中文说明) · [English](#english)

**项目主页 / Homepage:** https://jixiaolou.github.io/iidx-soundmix/ · **在线试听与调音 / Online tuner:** https://jixiaolou.github.io/iidx-soundmix/tools/audition.html · [下载 v0.2.0](release/iidx-soundmix-v0.2.0.zip)

一个面向 **Spice2x** 的本地原生音量插件：按游戏资源的相对路径，降低指定 SD9 系统 BGM 的音量，并把处理后的副本交给已有的 **LayeredFS** 加载。默认只压低 **A13** 与 **A15** 两段候选到 **30%**，其余候选以注释预设的形式附在配置里。配套的浏览器工具可在本机试听、用滑块调增益、生成并写入自己的 INI；仓库不附带游戏音频。

A native per-resource volume hook for **Spice2x**. It attenuates selected SD9 system music, writes same-sized copies under LayeredFS, and leaves the original game files untouched. The shipped default enables only candidates **A13** and **A15**, both at **30%**. A browser companion reads your own game files locally, previews the same gain rule, and generates or writes a new INI; no game audio is bundled.

---

## 中文说明

### 这个仓库包含什么

- **可直接安装的 v0.2.0 成品**：[发行压缩包](release/iidx-soundmix-v0.2.0.zip)，校验值见 [SHA256SUMS.txt](release/SHA256SUMS.txt)。ZIP 内有 DLL、双语 INI、预先建好的 LayeredFS 空目录标记，以及新的本地试听与调音页；`v0.1.0` 保留为早期版本。
- **简洁项目主页与在线工具**：[index.html](index.html) 是纯静态主页，[tools/audition.html](tools/audition.html) 是单文件、无外部资源的试听与增益调校页（GitHub Pages 从 `main` 分支根目录发布）。
- **完整源码与独立构建脚本**：[src/](src/)、[build.bat](build.bat)。无需旧游戏目录里的工程文件。
- **注释预设齐全的 INI**：[iidx-soundmix.ini](iidx-soundmix.ini)。仅 A13、A15 实际生效。
- **许可与第三方说明**：[LICENSE](LICENSE) 为 GPL-3.0-only；[third_party/spice-sdk/NOTICE.md](third_party/spice-sdk/NOTICE.md) 记录未修改的 Spice SDK 头文件来源。

> 仓库与所有发行包 **都不包含任何游戏音频、MP3 或抽出的声音文件**。已自动验证 C++ 核心与配置、原生生成结果、浏览器在 8 个增益档位与原插件的逐样本一致性、INI 生成/解析/写入、SDK 宿主启动清理，以及真实 Chrome 中的滑块/模式/导出交互。不同 Spice2x 构建、其他游戏版本和实机听感仍需按下方步骤在你的环境确认。

### 安装到游戏根目录

这里的“游戏根目录”指包含 `data` 文件夹、启动程序和 Spice2x 文件的目录。

1. 下载并解压 [iidx-soundmix-v0.2.0.zip](release/iidx-soundmix-v0.2.0.zip)。
2. 把压缩包里的 `iidx-soundmix.dll`、`iidx-soundmix.ini` 和整个 `data_mods` 文件夹复制到游戏根目录。希望离线试听时可以同时把包内的 `audition.html` 放在游戏根目录、与 `data` 同级。保留 ZIP 里的 `LICENSE` 即可。想使用自己调出的音量时，把工具生成的 INI 保存为游戏根目录的 `iidx-soundmix.ini`（覆盖前先备份原有的预设注释）。
3. 确认 `data_mods/000_iidx-soundmix/.keep` 存在。这个已存在的目录能保证 LayeredFS 在插件首次运行前就把它纳入扫描；不要只复制 DLL 和 INI 而漏掉目录。
4. 在游戏根目录打开 `spicecfg.exe`，进入 `Common` → `Inject DLL Hooks (-k)`。
5. 点击该项的值进入编辑，**保留已有条目**，在末尾追加 `||iidx-soundmix.dll`。若这一项原本为空，只填 `iidx-soundmix.dll` 即可。确认后保存。
6. 正常通过 Spice2x 启动游戏。插件是启动时加载的原生 hook，不需要常驻程序或联网。

![SpiceCfg：Common → Inject DLL Hooks (-k) 中已追加 iidx-soundmix.dll](assets/spicecfg-inject-dll-hooks.png)

*图中是已经追加 `iidx-soundmix.dll` 的状态。左侧旧 hook 的内容只是被输入框宽度截断，不代表要删掉原有项；`||` 用来分隔多个 hook。*

**前置条件：** 你需要支持原生 DLL hook（`-k`）的 Spice2x，以及由 `ifs_hook.dll` 提供的 LayeredFS。本仓库不重分发 Spice2x 或 `ifs_hook.dll`，也不替游戏安装程序。若不用 SpiceCfg，可在 Spice2x 启动参数中加入 `-k iidx-soundmix.dll`（同时保留原有参数）。

启动后查看游戏根目录的 `iidx-soundmix.log`。默认成功时应有 `configured=2 generated=2` 与 `done: configured=2 generated=2`；成功生成的两份副本位于 `data_mods/000_iidx-soundmix/sound/system/0/`，文件名分别以 `_l2.sd9` 和 `_l3.sd9` 结尾。

### 默认配置与 12 组注释预设

`[Volumes]` 下不带行首 `;` 的两条才是默认激活项，值均为 30：

~~~ini
[Volumes]
data/sound/system/0/syssd_bgm_default_l2.sd9 = 30
data/sound/system/0/syssd_bgm_default_l3.sd9 = 30
~~~

其余全部是整组注释的预设，文件名、用途、启用提醒都有中英双语注释：

| 预设 | 候选 | 目标与用法 |
|---|---|---|
| 默认 | A13、A15 | `system/0` 的 `default_l2`、`default_l3`，已启用，各 30% |
| 01–08 | A01–A08 | STANDARD、FREE、P-FREE、段位认定、STEPUP、HAZARD、ARENA、BPL BATTLE 的 `system/1` 选曲 BGM；各一条，值 30。启用时先注释默认两条，再取消本组数据行注释 |
| 09 | A09、A11，加上默认 A13、A15 | 保留默认两行，同时取消 `system/0` 的 `l0`、`l1` 两行，即四层整体 30% |
| 10 | A10、A12、A14、A16 | `system/1` 的四层整套，值 30。先注释默认两条，再取消本组四条 |
| 11 | 标题画面 BGM | `system/1/syssd_bgm_opening.sd9`，较长版本，值 30 |
| 12 | 标题画面 BGM | `system/0/syssd_bgm_opening.sd9`，较短版本，值 30；只取消游戏实际采用的那个版本 |

默认两行已经激活时，直接取消另一个替代预设会让两组同时生效，并不等于“切换”。请按各预设上方注释操作。带 `_preview` 的资源故意没有列为 INI 预设：仅从文件名不能证明它们会在实际待机界面播放。

### 配置规则与插件行为

- 只读取插件 DLL 同目录的 `iidx-soundmix.ini`，仅识别 `[Volumes]`。生效范围是 `1–100` 的整数，`100` 表示原声并从托管输出中移除该路径；小于 100 才生成副本。首次启动时读取，修改后需重启游戏。
- 配置是“路径 → 音量百分比”，不是全局音量。同一路径重复出现时最后一处生效；最后一处值无效会禁用该路径。整行以 `;` 或 `#` 开头才算注释，本仓库的说明都放在独立行，数据行后不要追加文字。
- 相对路径以游戏根目录为基准，接受 `/` 或 `\`、`./` 和位于游戏目录内的绝对路径；拒绝目录穿越、根外路径和非 `data/` 路径。候选编号与路径的对应可在试听页展开“精确来源与校验”查看。
- 插件只处理 **SD9 壳内的 RIFF/WAVE、4-bit Microsoft ADPCM**，已验证的系统音为双声道、44.1 kHz、每块 256 字节。它只按百分比缩放每个压缩块的 int16 delta 与两个预热样本，保留预测器选择与所有 ADPCM nibble。不转换编码，不改长度，不重新压缩，因此输出与输入字节数相同。
- 处理后副本写到 `data_mods/000_iidx-soundmix/`，由 `ifs_hook.dll` 的 LayeredFS 覆盖加载。原版 `data/sound/...` 文件不改写；配置文件缺失或不可读时移除插件此前托管的输出。不会处理 `.2dx`、其他编码或非系统音资源。
- 百分比是目标增益，但极低值受 ADPCM 量化步长限制。30% 实测很接近目标；个位数百分比可能比名义值更响，这不等于故障。参见下方验证数据。

### 在线试听、调增益并生成自己的 INI

**在线入口：** <https://jixiaolou.github.io/iidx-soundmix/tools/audition.html>。也可以用发行 ZIP 自带的新版 `audition.html` 离线打开。页面是单个自包含 HTML，不请求外部脚本、字体、统计或音频；23 张卡片对应 27 个资源路径（16 个主候选，加上 11 个 preview 文件合成为 7 段唯一声音）。仓库、ZIP 与静态站点均不托管任何抽出的 MP3/游戏音频。

1. **授权自己的文件。** 在线页面不能扫描磁盘：点 **“选择 data 文件夹”**，选择游戏根目录或其中的 `data` 文件夹；页面只从你授权的选择中按 `data/sound/system/…` 后缀匹配，应识别 27 / 27 个候选。直接双击离线页时同样选择文件夹。若离线页放在游戏根目录、通过本机 `http://localhost` / `127.0.0.1` 提供，点卡片可按相对路径读取；远程 GitHub Pages 页面不会尝试从站点抓取 `data/...`，也不会上传文件。
2. **先试听。** 点卡片上的 **“载入并播放”** 才会读取并解码该段，成功后出现原生播放器与帧数信息。同一时间只播放一段；“停止全部”暂停并回到开头。文件缺失或格式不符只影响对应卡片并显示错误。
3. **选择滑块模式。** “本地调音台”提供两个互斥开关：
   - **统一 / Unified：** 只显示并启用一个总滑块，作用于全部 27 个候选，初始 30%。生成 INI 时把全部 27 项都写成该值（即使选 100% 也写出全部条目，100 不衰减）。
   - **单独 / Individual：** 每张卡片下方、每个候选资源各有自己的滑块（27 个，含 B05–B07 的同段备选资源）。初始沿用发布默认：A13、A15 为 30%，其余 25 项为 100%（原始音量）；只把低于 100% 的项写入生成 INI，因此默认仍是两条。
   - 两模式各自保留设置，来回切换不会把统一值覆盖到单独列表，反之亦然；“恢复当前模式默认”只重置正在使用的模式。
4. **调整并试听。** 滑块范围是整数 1–100，输出值就是写入 INI 的百分比。数值低于 100 时，浏览器以与原插件的 `ApplySd9Gain` 相同规则缩放每个压缩块的 int16 delta 和两个预热样本（相同整数舍入与限幅），再解码为内存中的 PCM WAV；100% 保持原始解码。拖动时数值与 INI 预览即时变化；停止拖动后会按最新增益重新解码，已载入的试听段会刷新，并尝试保留原播放位置/播放状态（浏览器自动播放策略可能要求你再点一次播放器）。
5. **预览、写入或下载。** 展开“查看生成的 INI 实时预览”可看最终内容；这是独立的 UTF‑8、CRLF、带双语注释的新配置，不保留旧 INI 中的预设或手写注释。生成时统一模式含 27 条，单独模式只含 1–99 的项（全部调到 100 时是合法的空 `[Volumes]`）。点 **“写入 INI 文件…”** 后由 Chrome/Edge 的保存选择器让你决定文件名和位置；页面只在你的明确授权下调用 `createWritable()` → 写入 → `close()`，取消或失败不会谎称保存，也不会自动覆盖游戏文件。若浏览器不支持该 API，会提示并改用“下载 INI”；也可以随时直接下载。要用于插件，选择游戏根目录并确认写入 `iidx-soundmix.ini`（覆盖前自行备份原预设文件），然后重启游戏。

页面不把滑块值或音频写入 Cookie、本地存储或远端；音频与配置只在当前页面内存中处理。在线工具不需要 Python 或 Node；测试使用本机 Chrome、本地 HTTP 页和真实游戏文件完成，未启动任何自动下载或上传服务。

### 从源码构建与测试

环境：Windows x64、支持 x64 C++ 的 Visual Studio Build Tools（MSVC `cl`）；运行完整测试还需 Node.js（当前用 Node 24 验证）和 PATH 上的 `ffmpeg.exe`。仓库里的 `third_party/spice-sdk/include/spicesdk.h` 是唯一需要的 Spice SDK 文件。

~~~bat
cd /d path\to\iidx-soundmix
build.bat
node tests\run_all.mjs --game-root "E:\contents\contents"
~~~

- `build.bat` 只读取本仓库的 `src`、`third_party` 并生成 `build\iidx-soundmix.dll`；不向任何游戏目录复制文件。
- 不传 `--game-root` 也可以运行，可移植的构建、配置、路径、DSP、增益模型/INI 与页面静态检查会运行，真实音频用例显示跳过。也可设环境变量 `IIDX_GAME_ROOT`。测试只读取你的游戏文件，生成的测试输入/输出都在被忽略的 `build/` 下，绝不受版本控制。
- 新增 `tests/test_mix_model.mjs`：验证统一/单独初值、模式切换保值、1–100 边界、CRLF/唯一有序条目、默认仅 A13/A15、统一 27 条与空配置，并生成独立 INI 夹具；`test_core.exe` 用真正的 C++ 解析器/路径归一化读取这些夹具。`test_audition.mjs` 除独立 FFmpeg 外，还把浏览器解码结果与原插件输出在 A13、A15 的 `1/10/20/30/50/57/99/100` 八个整数增益上逐字节核对。完整套件还包含真实 A13/A15 原版、由测试 DLL 产生的覆盖副本、宿主生命周期及独立 FFmpeg RMS 比对。发行 DLL 从此仓库源码重建为 x64 原生二进制；页面、站点与仓库均不分发测试音频。

### 已验证的数据

| 项目 | 结果 |
|---|---|
| A13 原版解码 | 997,960 帧/声道，双声道 44,100 Hz；页面 JS 与 FFmpeg PCM 逐字节一致，3,991,840 字节 |
| A15 原版解码 | 967,704 帧/声道，双声道 44,100 Hz；逐字节一致，3,870,816 字节 |
| 页面候选 | 23 张卡/27 个资源路径；在游戏文件中找到 27/27；23 个代表音轨全部解码成功 |
| 浏览器增益保真 | A13、A15 在 1%、10%、20%、30%、50%、57%、99%、100% 共 16 个用例：页面 JS 的 PCM 与原生插件输出经 FFmpeg 解码后的 PCM **逐字节完全一致** |
| 30% 输出/原版 RMS 比 | A13 `0.29931`；A15 `0.29710` |
| 其余档位（独立 FFmpeg） | 20% 约 0.1987–0.2029；50% 约 0.4987–0.4993；1% 与 10% 受量化影响，仍比原声轻 |
| 宿主与清理 | 默认生成两份与核心测试输出哈希相同的副本；100、缺失 INI、无效输入时正确清理或拒绝，均不崩溃 |
| 生成的 INI | 纯模型与原生解析通过：默认单独 2 条（A13/A15=30）；自定义 3 条保留 1、57、99；空单独配置 0 条合法；统一 30/100 各解析为全部 27 条；仅 UTF‑8 注释、无音频或外链 |
| 真实 Chrome 交互（本机 HTTP） | 初始单独模式显示 27 个滑块、A13/A15=30、预览 2 条；切到统一只显示 1 个滑块，预览变 27 条；改统一为 57 后已载入 A13 自动按 57% 重解码，切回单独仍保存 A13=50 且重解码为 50%；重置恢复默认 |
| 文件写入 | Chrome 中模拟已授权的保存句柄：实际 `write(Blob)` 收到最终页面的 903 字节 UTF‑8，与预览逐字符一致且 `close()`；修改配置后显示“未保存最新版本”，取消/写入失败有独立且准确的提示；实际“下载 INI”落到浏览器下载并在磁盘核对内容后清理测试文件；390px 窄视口横向溢出为 0 |

### 许可证

除另有说明的第三方文件外，本仓库原创源码与文档采用 **GPL-3.0-only**。完整条款见 [LICENSE](LICENSE)；随附的 Spice SDK 头文件来自 Spice2x，未修改，详见第三方声明。软件按“现状”提供，不附带担保；使用第三方游戏加载器、修改游戏进程或公开分发二进制前，请自行确认所在地区的法律、游戏条款与许可义务。

---

## English

### What is in this repository

- **Installable v0.2.0 artifacts:** [release/iidx-soundmix-v0.2.0.zip](release/iidx-soundmix-v0.2.0.zip), with its digest in [SHA256SUMS.txt](release/SHA256SUMS.txt). The ZIP contains the DLL, bilingual INI, pre-created LayeredFS marker folder, and the new local audition and gain-tuning page; `v0.1.0` remains available as the earlier release.
- **Concise project homepage and online tool:** [index.html](index.html) is the static homepage and [tools/audition.html](tools/audition.html) is the self-contained, zero-external-resource audition, gain-tuning and INI export page. GitHub Pages serves them from the `main` branch root.
- **Complete source and standalone build script:** [src/](src/) and [build.bat](build.bat), with no dependency on the old game-directory project layout.
- **Annotated INI presets:** [iidx-soundmix.ini](iidx-soundmix.ini). Only A13 and A15 are enabled.
- **Licence and third-party notice:** [LICENSE](LICENSE) is GPL-3.0-only; [third_party/spice-sdk/NOTICE.md](third_party/spice-sdk/NOTICE.md) records the source and unmodified status of the bundled Spice SDK header.

> Neither the repository nor any release package bundles game audio, MP3 files or extracted sounds. Automated checks cover the C++ core and configuration, native outputs, sample-for-sample browser/plugin parity at eight gain levels, INI generation/parsing/writing, SDK-host loading and cleanup, and real Chrome slider, mode and export interactions. Other Spice2x builds, other game versions and actual in-game listening still need confirmation in your environment.

### Install into the game root

“Game root” here means the directory containing the `data` folder, the game executable and the Spice2x files.

1. Download and extract [iidx-soundmix-v0.2.0.zip](release/iidx-soundmix-v0.2.0.zip).
2. Copy `iidx-soundmix.dll`, `iidx-soundmix.ini` and the entire `data_mods` folder from the package into the game root. For offline audition, you may also put the packaged `audition.html` in the game root beside `data`. Keep the package's `LICENSE` with your copy. To use gains you tuned yourself, save the generated INI as `iidx-soundmix.ini` in the game root (back up the original annotated presets before overwriting them).
3. Verify that `data_mods/000_iidx-soundmix/.keep` exists. The pre-created folder lets LayeredFS include it before the plugin first runs; do not install only the DLL and INI.
4. Open `spicecfg.exe` in the game root. Go to `Common` → `Inject DLL Hooks (-k)`.
5. Click the value to edit it. **Keep the existing entries** and append `||iidx-soundmix.dll` at the end. If the field is empty, enter only `iidx-soundmix.dll`. Confirm and save.
6. Start the game through Spice2x normally. The plugin is a native hook loaded at launch; no background service or network connection is needed.

![SpiceCfg: iidx-soundmix.dll appended under Common → Inject DLL Hooks (-k)](assets/spicecfg-inject-dll-hooks.png)

*The value already includes `iidx-soundmix.dll` in the screenshot. Older entries are visibly clipped only because the field is narrow; do not delete them. `||` separates multiple hooks.*

**Prerequisites:** a Spice2x build that supports native DLL hooks (`-k`), plus LayeredFS supplied by `ifs_hook.dll`. This repository does not redistribute Spice2x or `ifs_hook.dll` and does not install the game for you. As a command-line alternative, add `-k iidx-soundmix.dll` to the Spice2x arguments while retaining your existing arguments.

After launch, inspect `iidx-soundmix.log` in the game root. With the defaults working, it should contain `configured=2 generated=2` and `done: configured=2 generated=2`. The two generated copies live under `data_mods/000_iidx-soundmix/sound/system/0/` and end in `_l2.sd9` and `_l3.sd9`.

### Defaults and the twelve commented presets

Only the two lines under `[Volumes]` without a leading `;` are active, both at 30:

~~~ini
[Volumes]
data/sound/system/0/syssd_bgm_default_l2.sd9 = 30
data/sound/system/0/syssd_bgm_default_l3.sd9 = 30
~~~

Every other preset is fully commented. Each group has bilingual notes explaining its filenames, purpose and how to enable it:

| Preset | Candidates | Target and use |
|---|---|---|
| Default | A13, A15 | `system/0/default_l2` and `default_l3`, already enabled at 30% |
| 01–08 | A01–A08 | The `system/1` song-selection BGM for STANDARD, FREE, P-FREE, DANI certification, STEPUP, HAZARD, ARENA and BPL BATTLE; one line each at 30. Comment out both defaults first, then uncomment the selected data line |
| 09 | A09, A11 plus default A13/A15 | Keep the default lines and uncomment both `system/0` lines for `l0` and `l1`: all four layers at 30% |
| 10 | A10, A12, A14, A16 | All four `system/1` layers at 30. Comment out the defaults first, then uncomment all four lines in this group |
| 11 | Title-screen BGM | `system/1/syssd_bgm_opening.sd9`, longer variant, at 30 |
| 12 | Title-screen BGM | `system/0/syssd_bgm_opening.sd9`, shorter variant, at 30; enable only the variant your game loads |

Uncommenting an alternative while the two defaults remain active makes both groups apply; that is not a switch. Follow each group's notes. Resources ending in `_preview` are deliberately not INI presets: their names alone do not prove that an idle screen actually plays them.

### Configuration and plugin behaviour

- The plugin reads only `iidx-soundmix.ini` beside its DLL and recognises only `[Volumes]`. Valid values are integers from 1 to 100. A value of 100 means original volume and removes that managed override; values below 100 generate a copy. Configuration is read at startup, so restart the game after edits.
- This is a per-path volume percentage, not master volume. If a path appears more than once, the last occurrence wins; an invalid final value disables that key. A line is a comment only when it begins with `;` or `#`. This repository's explanations use separate lines; do not append prose after a data value.
- Relative paths are resolved against the game root. Both `/` and `\`, a leading `./`, and absolute paths inside the game root are accepted. Traversal, paths outside the root and paths not under `data/` are rejected. Expand “精确来源与校验 / Exact source & checksum” on an audition card to map an ID to a path.
- Supported input is **RIFF/WAVE Microsoft ADPCM, 4-bit, wrapped in SD9**. The verified system sounds are stereo, 44.1 kHz and use 256-byte blocks. At a percentage, the plugin scales each compressed block's int16 delta and its two warm-up samples, preserving predictor selection and every ADPCM nibble. It does not transcode, alter duration or re-encode; output has exactly the same byte length as input.
- Processed copies are written under `data_mods/000_iidx-soundmix/` and overlaid by `ifs_hook.dll` through LayeredFS. Original `data/sound/...` files are never rewritten. Missing or unreadable configuration removes overrides previously managed by the plugin. It does not handle `.2dx`, other codecs or unrelated resources.
- The percentage is a target gain. At very low values ADPCM quantisation dominates; 30% is very close to target, while single-digit settings can sound louder than their nominal percentage. See the measurements below.

### Audition online, tune gain, and generate your own INI

**Online entry point:** <https://jixiaolou.github.io/iidx-soundmix/tools/audition.html>. You can also open the new `audition.html` from the release ZIP offline. It is one self-contained HTML page and requests no external scripts, fonts, analytics or audio. Its 23 cards cover 27 resource paths: 16 primary candidates plus 11 preview files representing 7 unique preview sounds. Neither the repository, ZIP packages nor the static site hosts extracted MP3s or game audio.

1. **Grant access to your own files.** A hosted page cannot scan your disk. Press **“选择 data 文件夹 / Choose data folder”** and select your game root or its `data` folder. The page matches only the relative `data/sound/system/…` suffix inside the folder you grant and should find 27 of 27 candidates. When opening the offline copy by double-click, use the same folder chooser. If the offline copy sits in the game root and is served from loopback (`http://localhost` or `127.0.0.1`), cards may read relative paths directly. A remote GitHub Pages page never attempts to fetch `data/...` from the site, and nothing is uploaded.
2. **Audition first.** Press **“载入并播放 / Load & play”** on a card to read and decode that clip on first use. The native player and frame information appear on success. Only one clip plays at a time; Stop all pauses and resets its time. Missing or unsupported files affect only the relevant card and show an error.
3. **Choose a slider mode.** The Local Tuner has two mutually exclusive buttons:
   - **Unified:** only one master slider is shown and active. It applies to all 27 candidates and starts at 30%. The generated INI writes all 27 candidates at that value, including 100% (all 27 entries are still written; 100 is unity).
   - **Individual:** every card has its own slider beneath it for each candidate resource (27 sliders total, including the same-sound alternate resources on B05–B07). Defaults match the shipped INI: A13 and A15 at 30%, the other 25 at 100% (original volume). Only items below 100% are exported, so the default export still contains exactly two lines.
   - The modes retain separate settings. Switching back and forth never copies the unified value over the individual list or vice versa. “Reset this mode” resets only the active mode.
4. **Tune and preview.** Sliders use integers 1–100, and the shown number is the percentage written to the INI. Below 100%, the browser applies the same rule as native `ApplySd9Gain`: it scales each compressed block’s signed int16 delta and both warm-up samples with the same integer rounding and clamping, then decodes to in-memory PCM WAV. At 100% it decodes the original unchanged. Values and the INI preview update while dragging. Once dragging settles, loaded clips are re-decoded at the latest gain; the page tries to keep their playback position and playing state (browser autoplay policy may still require you to press the player again).
5. **Preview, write or download.** Expand “查看生成的 INI 实时预览 / Preview generated INI” to see the final text. It is a fresh standalone UTF‑8, CRLF configuration with bilingual comments; it does not preserve presets or hand-written comments from an older file. Unified output contains 27 entries; Individual output contains only values from 1 to 99 (all at 100 is a valid `[Volumes]` with no overrides). **“写入 INI 文件… / Write INI to file…”** invokes Chrome/Edge’s save picker so you choose the filename and location yourself. Only after that explicit grant does the page call `createWritable()` → write → `close()`. Cancellation or failure is reported honestly, and the page never overwrites game files on its own. Browsers without the API are told to use **Download INI**, which is also always available. To use the settings with the plugin, choose the game root and confirm `iidx-soundmix.ini` (back up the shipped preset annotations first), then restart the game.

Slider values and audio are not written to cookies, local storage or a server; decoding and configuration stay in current page memory. The online tool needs neither Python nor Node. Acceptance ran in real Chrome against a local HTTP page and actual game files; no upload or automatic download service was started.

### Build and test from source

Requirements: Windows x64 and Visual Studio Build Tools with the x64 C++ toolchain (MSVC `cl`). Full tests also need Node.js (verified with Node 24) and `ffmpeg.exe` on PATH. The only Spice SDK file required is the bundled `third_party/spice-sdk/include/spicesdk.h`.

~~~bat
cd /d path\to\iidx-soundmix
build.bat
node tests\run_all.mjs --game-root "E:\contents\contents"
~~~

- `build.bat` uses only this repository's `src` and `third_party` and writes `build\iidx-soundmix.dll`. It never copies files into a game installation.
- The suite also runs without `--game-root`: portable build, configuration, path, DSP, gain-model/INI and page-static checks run, while real-audio cases report skipped. You can set `IIDX_GAME_ROOT` instead. Tests read your game files, and every generated fixture/output stays under ignored `build/`, never in version control.
- `tests/test_mix_model.mjs` verifies unified/individual defaults, separate state, 1–100 bounds, CRLF, unique ordered entries, the two-line default, 27-line unified output and a valid empty config, and emits independent INI fixtures. The real C++ parser and path normaliser in `test_core.exe` consume those fixtures. `test_audition.mjs` additionally compares browser decoding with native-plugin outputs for A13 and A15 at eight integer gains: `1/10/20/30/50/57/99/100`, byte-for-byte after FFmpeg reference decoding. The full suite also includes real originals, overrides produced through the test DLL, host lifecycle and independent FFmpeg RMS checks. The release DLL is rebuilt from this repository as a native x64 binary; the page, site and repository ship no test audio.

### Measured results

| Check | Result |
|---|---|
| Original A13 decoded by page JS | 997,960 frames/channel, stereo 44,100 Hz; byte-identical to FFmpeg PCM, 3,991,840 bytes |
| Original A15 decoded by page JS | 967,704 frames/channel, stereo 44,100 Hz; byte-identical, 3,870,816 bytes |
| Page candidates | 23 cards / 27 resource paths; 27/27 found in game data; all 23 representative sounds decoded |
| Browser gain fidelity | A13 and A15 at 1%, 10%, 20%, 30%, 50%, 57%, 99% and 100%: 16 cases in total; page JS PCM is **byte-for-byte identical** to FFmpeg-decoded output from the native plugin |
| 30% output/original RMS ratio | A13 `0.29931`; A15 `0.29710` |
| Other levels, independent FFmpeg | 20% about 0.1987–0.2029; 50% about 0.4987–0.4993; 1% and 10% are affected by quantisation but remain quieter than original |
| Host and cleanup | Defaults produce two overrides with the same hashes as core-test output; value 100, missing INI and invalid input clean up or reject without crashing |
| Generated INI | Pure model and native parser pass: default Individual exports two entries (A13/A15 = 30); custom Individual keeps three entries at 1, 57 and 99; empty Individual is valid with zero entries; Unified 30/100 each parse as all 27 entries; UTF‑8 comments only, no audio or URLs |
| Real Chrome interaction (local HTTP) | Initial Individual mode shows 27 sliders, A13/A15 at 30, two preview entries. Unified shows exactly one slider and 27 preview entries. Changing Unified to 57 re-decodes loaded A13 at 57%; switching back preserves Individual A13 = 50 and re-decodes it at 50%. Reset restores that mode’s defaults |
| File writing | With an authorized save handle in Chrome, `write(Blob)` receives the final page’s exact 903-byte UTF‑8 preview and `close()` is called. Changing settings afterward warns that the latest version is unsaved. Cancellation and write failure have distinct, truthful messages. A real Download INI completed on disk; its readable contents were checked as the generated default before removing the test artifact. Zero horizontal overflow at a 390 px viewport |

### Licence

Original source and documentation in this repository are licensed under **GPL-3.0-only**, unless a third-party file says otherwise. Read the full terms in [LICENSE](LICENSE). The accompanying Spice SDK header is an unmodified file from Spice2x; see its third-party notice. Software is provided “as is”, without warranty. Check applicable law, game terms and licence obligations before using third-party game loaders, modifying a game process, or redistributing binaries.
