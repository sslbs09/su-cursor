# su-cursor · macOS 41.2.0

macOS 12 及以上　·　Apple 芯片和 Intel 共用一个 `su-cursor.app`

**Neatb**　·　X [@xsxsslbs](https://x.com/xsxsslbs)　·　B 站 **新手星**　·　[1598184627@qq.com](mailto:1598184627@qq.com)

## 从这里开始

1. 解压 `su-cursor-macOS-Universal.zip`，把 `su-cursor.app` 拖到「应用程序」。`Examples` 中有 Luna 和 Lily 两个模型示例。
2. 首次打开会显示设置。关掉设置后，狐狸继续跟随指针。点菜单栏粉色 **S → 设置** 可以回来，**退出** 会一起关掉狐狸和玩具。
3. 语言入口在面板顶栏和菜单栏的 **Language**。可以跟随系统，也可以选简体中文、English、日本語、Français、Español 或 한국어。
4. 切到 **动作与玩具 → 桌面玩具**，点毛线球。把鼠标移到桌面空白处稍停，等狐狸靠过来。用左键拖球，松手抛出，右键点球收起。窗口会把点击传给下面的应用，建议在空白地方玩。

本地预览 ZIP 使用测试证书签名，尚未通过 Apple 公证。macOS 可能拦截下载的副本。可以在 Mac 上按下文从源码构建。

## 设置与快捷键

在面板内按功能键。如果键盘把音量或亮度当作首选功能，同时按住 **Fn**。

| 键 | 入口 | 可以做的事 |
|---|---|---|
| F1 | 跟随 | 调整大小、距离、灵敏度、透明度、入睡时间。按需要打开定位环、奔跑缩小、打字隐藏和全屏隐藏 |
| F2 | 动作与玩具 | 试试蹭脸、拱鼠标、抱住、摸肚子和误咬后舔舔。可独立开关哈气、撒娇和误咬 |
| F3 | 造型 | 六套预设和 24 个自定义位置，调整体型、毛长、花纹、耳饰、眼睛、描边和配色 |
| F4 | 偏好 | 深浅主题、动作音效、七种光效主题、点击短句、PNG 贴纸、翻译模板和系统选项 |
| F5 | 衣橱巡演 | 只在左侧预览各套服装的专属动作，按 Esc 结束。拖动预览区可换角度 |
| F6 | 狐狸与服装 | 导入、预览、使用、移出模型库，或切回内置狐狸 |
| F7 | 检查更新 | 独立版按需检查。预览版确认后在浏览器下载对应版本的 Mac 包，退出旧版后替换应用 |
| F8 | 衣橱 | 八套衣服，每套两个专属动作。圣诞装与圣诞帽在 12 月 25 日开放，正月初一自动穿旗袍，平时也能选旗袍 |
| F9 | 帮助与反馈 | 导出日志、联系作者、打开模型教程、选择是否接收新版提醒 |

- **玩具** 有毛线球、小老鼠、羽毛和小鱼。可以现在投放，也可以设置闲置时出现哪一种或随机选择。大小范围是 35% 到 100%，默认 55%。
- **毛色** 可选默认、全部统一或逐套设置。点色块调整 RGB，或输入六位十六进制色号。用 `.sucolor` 交换配色，用 `.sulook` 交换造型。
- **导入** 在 F6 选择 `Examples/Luna.supack` 或 `Examples/Lily.supack`，先看左侧效果，再点「使用」。菜单栏的快速导入会直接应用。最多保存 32 份模型，每份不超过 1 MiB。移出时把库内的副本送进废纸篓。原文件不变。
- **偏好** 里的自定义短句优先于贴纸。PNG 最大 1 MiB，单边不超过 2048 像素。独立版可启用 **Control + Option + Shift + C** 暂停或恢复。登录时启动需要 macOS 13 及以上。
- **保存** 通过 macOS 用户偏好保存设置和造型。导入的模型在 `~/Library/Application Support/su-cursor/`。替换应用时保留这两个位置。

## 遇到问题怎么办

打开菜单栏 **S → 帮助与反馈**，或在设置里按 **F4 → 帮助与反馈**。点 **导出最近日志**，在系统保存窗口里选择位置。打开文本核对内容，附上问题发生时间、操作步骤、预期和实际表现，发给 **Neatb**。可点邮件地址新建邮件、复制邮箱、打开 [GitHub Issues](https://github.com/sslbs09/su-cursor/issues)、[X](https://x.com/xsxsslbs) 或在 [B 站搜索新手星](https://search.bilibili.com/upuser?keyword=%E6%96%B0%E6%89%8B%E6%98%9F)。

日志留在本机用户偏好里，最多保留最近 80 条应用事件。导出文本含版本、程序架构、UTC 时间和固定事件名，涵盖启动、设置加载、模型导入结果、快捷键或文件失败、更新检查结果等。程序不会把日志附到邮件或上传。需要分享时请自己添加附件。

**新版提醒**默认关闭。开启后，独立版在启动时向 GitHub 查询最新发行信息，每 24 小时最多一次。只有发现含 Mac 安装包的更高版本才会提醒。你确认后才开始下载。随时可按 **F7** 主动检查。

**自制模型教程** 会打开 [OBJ 转换与 SUPACK 分组说明](https://github.com/sslbs09/su-cursor/blob/main/docs/ModelPacks.md)。可先试用随包的两份示例，再把自己的模型转成 `.supack`，在 **F6** 预览后点「使用」。

## 在 Mac 上验收

在已解压的应用所在目录执行以下命令。

```bash
app=./su-cursor.app
/usr/bin/lipo -archs "$app/Contents/MacOS/su-cursor"
/usr/bin/codesign --verify --deep --strict --verbose=2 "$app"
"$app/Contents/MacOS/su-cursor" --self-test
```

自检会建立离屏窗口、遍历六种语言的菜单、绘制一帧冬装、加载本地 WebKit 面板，等到收到首帧后关闭面板。实机体验还要检查跨屏、打字隐藏、睡眠唤醒、拖抛和右键收球、导入后重启、关闭设置后重新打开。

### 源码构建

安装 Xcode 命令行工具，进入源码根目录。

```bash
bash mac/build-mac.sh
```

脚本会在 `build/mac.*/` 运行核心测试，编译两种架构，生成本机临时签名，压缩并重新解压验证。仓库的 **Actions → macOS Universal → Run workflow** 在两种处理器上串行执行同一个脚本。工作流产物不带分发证书。

### 分发签名和更新

在已配好 Developer ID Application、钥匙串公证配置的 Mac 上设置 `SU_SIGN_IDENTITY` 和 `SU_NOTARY_PROFILE`，再运行构建命令。脚本会启用强化运行时，验证签名，等待公证通过，装订并复核解压副本。参见 [Apple 公证步骤](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution/)。

需要应用内安装更新时，另备 [Sparkle 2.11.2 或更高的 2.x 发行包](https://github.com/sparkle-project/Sparkle/releases)，将 `SU_SPARKLE_ROOT` 指向包含框架、许可证和 `bin` 的绝对目录。首次在分发用钥匙串运行 `"$SU_SPARKLE_ROOT/bin/generate_keys"`。沿用该钥匙串签后续更新。

```bash
export SU_SIGN_IDENTITY='Developer ID Application: Your Name (TEAMID)'
export SU_NOTARY_PROFILE='su-cursor-notary'
export SU_SPARKLE_ROOT="$HOME/Tools/Sparkle"
bash mac/build-mac.sh
```

脚本读取更新公钥，嵌入框架，为最终 ZIP 和 `appcast.xml` 签名并复验。在 `sslbs09/su-cursor` 的同一份 `v41.2.0` 正式发行中附上这两个文件。版本号取自 `mac/Info.plist` 的两个版本字段。下次发行同时更新两个字段和标签。启用 Sparkle 后，手动检查使用签名更新源。可选的启动提醒只查询 GitHub 发行信息。参见 [Sparkle 设置](https://sparkle-project.org/documentation/customization/)。

## 桌宠联动

宿主直接启动 `su-cursor.app/Contents/MacOS/su-cursor --parent <宿主PID>` 并保持标准输入管道。可加 `--settings`。收到 `ready` 后，每行传一条 `settings`、`pause`、`resume`、`birthday`、`anniversary`、`festival` 或 `quit`。暂停与恢复分别返回 `paused` 和 `resumed`。开启特色动作时，节日类事件会等待空闲再播放，同类合并，最多保留 60 秒。宿主退出或管道关闭时跟随结束。

## English quick start

Move `su-cursor.app` to Applications and open it. The settings panel opens on first launch. Use **Language** at the top or click the pink **S** in the menu bar to reopen settings. Press **F2 → Desktop toys** to throw a yarn ball, **F3** to edit a look, **F6** to preview an example model, and **F8** to choose an outfit. Hold **Fn** if your keyboard uses the function keys for media controls.

The local preview uses a test certificate and has not been notarized by Apple. Build locally with `bash mac/build-mac.sh` from the source root on a Mac with the Xcode Command Line Tools installed. The preview downloads updates through your browser. Replace the app after quitting the old copy.
