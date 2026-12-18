# iidx-soundmix

[简体中文](#中文说明) · [English](#english)

一个面向 **Spice2x** 的本地原生音量插件：按游戏资源的相对路径，降低指定 SD9 系统 BGM 的音量，并把处理后的副本交给已有的 **LayeredFS** 加载。默认只压低 **A13** 与 **A15** 两段候选到 **30%**，其余候选以注释预设的形式附在配置里。

A native per-resource volume hook for **Spice2x**. It attenuates selected SD9 system music, writes same-sized copies under LayeredFS, and leaves the original game files untouched. The shipped default enables only candidates **A13** and **A15**, both at **30%**.

---

## 中文说明

### 这个仓库包含什么

- **可直接安装的 v0.1.0 成品**：[发行压缩包](release/iidx-soundmix-v0.1.0.zip)，校验值见 [SHA256SUMS.txt](release/SHA256SUMS.txt)。ZIP 内有 DLL、双语 INI、预先建好的 LayeredFS 空目录标记，以及可选的本地试听页。
- **完整源码与独立构建脚本**：[src/](src/)、[build.bat](build.bat)。无需旧游戏目录里的工程文件。
- **注释预设齐全的 INI**：[iidx-soundmix.ini](iidx-soundmix.ini)。仅 A13、A15 实际生效。
- **读取你自己游戏文件的试听页**：[tools/audition.html](tools/audition.html)。仓库和 ZIP **都不包含任何游戏音频或 MP3**。
- **许可与第三方说明**：[LICENSE](LICENSE) 为 GPL-3.0；[third_party/spice-sdk/NOTICE.md](third_party/spice-sdk/NOTICE.md) 记录未修改的 Spice SDK 头文件来源。

> 当前验证到 C++ 核心与配置、真实 A13/A15 的独立解码比对、SDK 宿主的启动与清理流程，以及浏览器中读取本机文件的解码播放。不同 Spice2x 构建、其他游戏版本和实机听感仍需按下方步骤在你的环境确认。

### 安装到游戏根目录

这里的“游戏根目录”指包含 `data` 文件夹、启动程序和 Spice2x 文件的目录。

1. 下载并解压 [iidx-soundmix-v0.1.0.zip](release/iidx-soundmix-v0.1.0.zip)。
2. 把压缩包里的 `iidx-soundmix.dll`、`iidx-soundmix.ini` 和整个 `data_mods` 文件夹复制到游戏根目录。希望试听时可以同时复制 `audition.html`。保留 ZIP 里的 `LICENSE` 即可。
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

### 用本地试听页确认“是哪一段”

仓库不再提供抽出的 MP3，也不做静态网站。`tools/audition.html` 是一个单文件、无外部资源的本地工具：23 张卡片对应 27 个资源名（16 个主候选，加上 11 个 preview 文件合成为 7 段唯一声音）。它会在你播放时才读取自己的游戏文件，在浏览器里把 SD9/ADPCM 解码为内存中的 PCM，再交给原生播放器；不会上传或写入任何内容。

1. 把 `tools/audition.html` 复制到游戏根目录，与 `data` 文件夹同级，然后推荐用当前版本的 Chrome 或 Edge 打开。
2. 直接双击时，浏览器出于本地文件安全限制不会自动读取相邻的 `data`。点页面上的 **“选择 data 文件夹 / Choose data folder”**，选择游戏根目录，或选择其中的 `data` 文件夹。页面会按 `data/sound/system/…` 后缀匹配你的文件，识别出 27 / 27 个候选。
3. 点某张卡的 **“载入并播放”**。首次只读取和解码这一段；成功后显示原生播放器与帧数信息。一次只会播放一段；“停止全部”会暂停并回到开头。若文件不全或格式不符，只影响对应卡片并显示错误。

不需要安装 Python 或 Node。若游戏目录与页面都在本地 HTTP 服务的根下，也可以自动按相对路径 `data/sound/...` 读取；这时页面顶部会提示可直接点卡片。否则用上面的文件夹选择即可。本地解码由页面内嵌的纯 JavaScript 实现，测试已对 A13/A15 与原版 FFmpeg 解码逐样本一致，并实测浏览器通过 Blob 播放。

### 从源码构建与测试

环境：Windows x64、支持 x64 C++ 的 Visual Studio Build Tools（MSVC `cl`）；运行完整测试还需 Node.js（当前用 Node 24 验证）和 PATH 上的 `ffmpeg.exe`。仓库里的 `third_party/spice-sdk/include/spicesdk.h` 是唯一需要的 Spice SDK 文件。

~~~bat
cd /d path\to\iidx-soundmix
build.bat
node tests\run_all.mjs --game-root "E:\contents\contents"
~~~

- `build.bat` 只读取本仓库的 `src`、`third_party` 并生成 `build\iidx-soundmix.dll`；不向任何游戏目录复制文件。
- 不传 `--game-root` 也可以运行，可移植的构建、配置、路径、DSP 与页面静态检查会运行，真实音频用例显示跳过。也可设环境变量 `IIDX_GAME_ROOT`。测试只读取你的游戏文件，生成的测试输入/输出都在被忽略的 `build\` 下，绝不受版本控制。
- 测试包括 C++ 核心/配置/路径、真实 A13/A15、由测试 DLL 产生的覆盖副本、宿主生命周期、HTML 内嵌解码器，以及独立 FFmpeg RMS 比对。发行 DLL 就是从此仓库源码重新构建的 x64 原生二进制；页面和仓库均不打包测试音频。

### 已验证的数据

| 项目 | 结果 |
|---|---|
| A13 原版解码 | 997,960 帧/声道，双声道 44,100 Hz；页面 JS 与 FFmpeg PCM 逐字节一致，3,991,840 字节 |
| A15 原版解码 | 967,704 帧/声道，双声道 44,100 Hz；逐字节一致，3,870,816 字节 |
| 页面候选 | 23 张卡/27 个资源路径；在游戏文件中找到 27/27；23 个代表音轨全部解码成功 |
| 30% 输出/原版 RMS 比 | A13 `0.29931`；A15 `0.29710` |
| 其余档位（独立 FFmpeg） | 20% 约 0.1987–0.2029；50% 约 0.4987–0.4993；1% 与 10% 受量化影响，仍比原声轻 |
| 宿主与清理 | 默认生成两份与核心测试输出哈希相同的副本；100、缺失 INI、无效输入时正确清理或拒绝，均不崩溃 |
| 实际浏览器 | 页面零外部引用、未载入时播放器隐藏；本机文件模式解码 A13 约 46 ms、A15 约 29 ms；后一段开始前一段暂停；停止全部回到 0 |

### 许可证

除另有说明的第三方文件外，本仓库原创源码与文档采用 **GPL-3.0-only**。完整条款见 [LICENSE](LICENSE)；随附的 Spice SDK 头文件来自 Spice2x，未修改，详见第三方声明。软件按“现状”提供，不附带担保；使用第三方游戏加载器、修改游戏进程或公开分发二进制前，请自行确认所在地区的法律、游戏条款与许可义务。

---

## English

### What is in this repository

- **Installable v0.1.0 artifacts:** [release/iidx-soundmix-v0.1.0.zip](release/iidx-soundmix-v0.1.0.zip), with its digest in [SHA256SUMS.txt](release/SHA256SUMS.txt). The ZIP contains the DLL, bilingual INI, pre-created LayeredFS marker folder, and the optional local audition page.
- **Complete source and standalone build script:** [src/](src/) and [build.bat](build.bat), with no dependency on the old game-directory project layout.
- **Annotated INI presets:** [iidx-soundmix.ini](iidx-soundmix.ini). Only A13 and A15 are enabled.
- **An audition page that reads your own game files:** [tools/audition.html](tools/audition.html). Neither the repository nor the ZIP bundles game audio or MP3 files.
- **Licence and third-party notice:** [LICENSE](LICENSE) is GPL-3.0; [third_party/spice-sdk/NOTICE.md](third_party/spice-sdk/NOTICE.md) records the source and unmodified status of the bundled Spice SDK header.

> Verification currently covers the C++ core and configuration, independent decoding of real A13/A15 files, SDK-host loading and cleanup, and browser playback from local files. Other Spice2x builds, other game versions and actual in-game listening still need confirmation in your environment.

### Install into the game root

“Game root” here means the directory containing the `data` folder, the game executable and the Spice2x files.

1. Download and extract [iidx-soundmix-v0.1.0.zip](release/iidx-soundmix-v0.1.0.zip).
2. Copy `iidx-soundmix.dll`, `iidx-soundmix.ini` and the entire `data_mods` folder from the package into the game root. Copy `audition.html` there too if you want local audition. Keep the package's `LICENSE` with your copy.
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

### Use the local audition page to identify the right track

No extracted MP3 files and no static website are shipped. `tools/audition.html` is one self-contained local file with no external resources. Its 23 cards cover 27 resource names: 16 primary candidates, plus 7 unique preview sounds represented by 11 preview files. It reads your files only when you ask to play one, decodes SD9/ADPCM to in-memory PCM in the browser, then hands a standard PCM WAV to the native player. Nothing is uploaded or written.

1. Copy `tools/audition.html` to the game root, beside `data`, and open it in a current Chrome or Edge window.
2. When opened by double-click, browser local-file security prevents automatic reading of the neighbouring `data` folder. Press **“选择 data 文件夹 / Choose data folder”** and choose the game root or its `data` folder. Matching uses the relative `data/sound/system/…` suffix and should identify 27 of 27 candidates.
3. Press **“载入并播放”** on a card. Only that clip is read and decoded on first use; on success the native player and frame count appear. Only one clip plays at a time, and Stop all pauses/resets its current time. Missing files or unsupported input affect only the relevant card and show an error.

No Python or Node installation is needed. If the game files are under the same local HTTP root as this page, it can also fetch the relative `data/sound/...` paths directly and the top status line will say so. Otherwise use folder selection as above. The local decoder is plain JavaScript embedded in the page. Its A13/A15 PCM matches FFmpeg sample-for-sample, and playback from the resulting Blob was exercised in a real Chrome instance.

### Build and test from source

Requirements: Windows x64 and Visual Studio Build Tools with the x64 C++ toolchain (MSVC `cl`). Full tests also need Node.js (verified with Node 24) and `ffmpeg.exe` on PATH. The only Spice SDK file required is the bundled `third_party/spice-sdk/include/spicesdk.h`.

~~~bat
cd /d path\to\iidx-soundmix
build.bat
node tests\run_all.mjs --game-root "E:\contents\contents"
~~~

- `build.bat` uses only this repository's `src` and `third_party` and writes `build\iidx-soundmix.dll`. It never copies files into a game installation.
- The suite also runs without `--game-root`: portable build, configuration, path, DSP and page-static checks run, while real-audio cases report skipped. You can set `IIDX_GAME_ROOT` instead. Tests read your game files, and every generated fixture/output stays under ignored `build\`, never in version control.
- Checks cover the C++ core, INI and path policy, real A13/A15, exact overrides produced through the test DLL, host lifecycle, the embedded page decoder, and independent FFmpeg RMS comparisons. The release DLL is rebuilt from this repository's source as a native x64 binary. No test audio is included in the repository or package.

### Measured results

| Check | Result |
|---|---|
| Original A13 decoded by page JS | 997,960 frames/channel, stereo 44,100 Hz; byte-identical to FFmpeg PCM, 3,991,840 bytes |
| Original A15 decoded by page JS | 967,704 frames/channel, stereo 44,100 Hz; byte-identical, 3,870,816 bytes |
| Page candidates | 23 cards / 27 resource paths; 27/27 found in game data; all 23 representative sounds decoded |
| 30% output/original RMS ratio | A13 `0.29931`; A15 `0.29710` |
| Other levels, independent FFmpeg | 20% about 0.1987–0.2029; 50% about 0.4987–0.4993; 1% and 10% are affected by quantisation but remain quieter than original |
| Host and cleanup | Defaults produce two overrides with the same hashes as core-test output; value 100, missing INI and invalid input clean up or reject without crashing |
| Real browser | Zero external page references; native players hidden until loaded; local-file mode decoded A13 in about 46 ms and A15 in about 29 ms; starting the second paused the first; Stop all reset both to zero |

### Licence

Original source and documentation in this repository are licensed under **GPL-3.0-only**, unless a third-party file says otherwise. Read the full terms in [LICENSE](LICENSE). The accompanying Spice SDK header is an unmodified file from Spice2x; see its third-party notice. Software is provided “as is”, without warranty. Check applicable law, game terms and licence obligations before using third-party game loaders, modifying a game process, or redistributing binaries.
