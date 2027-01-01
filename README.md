# su-cursor · 随行小狐狸

[常见问题](docs/FAQ.md)　·　[English](README_EN.md)　·　[Android](android/README.md)　·　[macOS](mac/README.md)　·　[Windows 入门](新手教程/快速开始.md)　·　[导入狐狸与服装](docs/ModelPacks.md)　·　[在线更新与编译](docs/Updates.md)

鼠标慢慢移动，苏苏洛就跟着散步。停下来，试试让它把爪子搭在指针上。忙完回来，也许会看见它已经蜷起来睡着了。

**Neatb**　·　X [@xsxsslbs](https://x.com/xsxsslbs)　·　B 站 **新手星**　·　[1598184627@qq.com](mailto:1598184627@qq.com)

![苏苏洛与鼠标指针](docs/images/cover.png)

设置、模型和最近日志保存在本机，日志由你自己导出、发送。新版本提醒默认关闭。开启后，每 24 小时最多自动查一次 GitHub，确认后才下载。[常见问题与联系作者](docs/FAQ.md) · [下载图文入门并离线阅读](docs/Start.html) · [试用星形背饰](examples/Star.supack)

## 下载

| 系统 | 下载 41.2.0 | 打开菜单 |
|---|---|---|
| Windows 10 / 11 x64 | [便携版](https://github.com/sslbs09/su-cursor/releases/latest/download/su-cursor-Windows-x64.zip) | 任务栏托盘里的小狐狸 |
| macOS 12 及以上 · Apple 芯片和 Intel | [Universal 预览版](https://github.com/sslbs09/su-cursor/releases/latest/download/su-cursor-macOS-Universal.zip) · [使用与编译](mac/README.md) | 菜单栏里的粉色 S |
| Android 8.0 及以上 | [Android 体验版使用说明](android/README.md) | 打开手机应用，底栏选择「桌面」 |

### Android

在手机上打开 `su-cursor-Android.apk`。点夜景或用手指画一条路线，小狐狸会追过来。应用内玩耍无需悬浮权限。在「桌面」启用动态壁纸和悬浮宠，可让狐狸在主屏跟手。切换到其他应用后默认点按穿透，进入隐藏状态栏的全屏页面时自动让开。遇到点不动的按钮，展开通知点「暂时隐藏」，用完点「恢复显示」。想互动就点「逗它跑」，从狐狸身上划开，松手后恢复穿透。

「衣橱 → 模型库」可导入自己的狐狸和服装，也能离线试穿 Luna 和 Lily。点「设置 → 检查更新」下载新版本，安装前由系统确认。

<img src="docs/images/android.png" alt="Android 版衣橱和三维小狐狸" width="285"> <img src="docs/images/android-library.png" alt="预览 Luna，当前使用 Lily" width="285">

### macOS

把 `su-cursor.app` 拖进「应用程序」。第一次打开就能看到设置，之后点菜单栏粉色 **S → 设置**。按 **F2 → 桌面玩具** 投放毛线球、小老鼠、羽毛或小鱼。按 **F6** 可先预览再使用 Luna 和 Lily。顶栏 **Language** 可切换六种语言。

![Mac 设置面板与 C++ 模型联调预览](docs/images/mac-toys.png)

上图为 WebKit 面板联调预览。本地预览包用测试证书签名，尚未经过 Apple 公证。

### Windows 10 / 11 x64

[**下载 Windows x64 便携版**](https://github.com/sslbs09/su-cursor/releases/latest/download/su-cursor-Windows-x64.zip)　·　[发行记录](https://github.com/sslbs09/su-cursor/releases/latest)　·　[更新日志](CHANGELOG.md)

将 `su-cursor-Windows-x64.zip` 完整解压到可写目录。双击 `su-cursor.exe`。第一次启动会打开设置，之后左键点托盘里的小狐狸就能回来。中键暂停或继续，右键可以换衣服、玩耍和退出。

**Language** 在左上角。按 `Ctrl + L` 也能切换简体中文、日本語、한국어、English、Français、Español，或跟随系统。

![跟随与显示](docs/images/follow.png)

## Windows 41.2.0 新增

- **设置面板** 把跟随、衣橱、动作与玩具、造型、偏好分成五页。左侧可以拖动看背面，点缩略图换装。深色与浅色主题都能跟着衣服变换强调色。
- **F8 衣橱** 可直接挑服装、试专属动作。按 F5 巡演只在预览里展示。
- **F6 狐狸与服装** 可导入独立三维模型或新衣服，先旋转、试姿势，再决定是否切换。包里有「星邮 Luna」和「薄荷铃兰 Lily」两份示例。
- **F9 帮助与反馈** 可导出最近日志、联系作者、查看模型教程或开关新版本提醒。安卓在「设置」中打开帮助。
- **F7 检查更新** 从 `sslbs09/su-cursor` 获取最新正式版。点「下载并安装」后会自动重启，保留你的设置和模型。

![预览新服装](docs/images/library-lily.png)

## 设置快捷键

| 设置快捷键 | 可以做什么 |
|---|---|
| F1 跟随 | 调大小、距离、灵敏度、透明度和入睡时间。设置打字、全屏时是否隐藏 |
| F2 动作与玩具 | 蹭蹭脸、鼻尖轻拱、抱住不放、摸肚子、误咬后舔舔。也可以扔毛线球、逗小老鼠 |
| F3 造型 | 留下 24 套自定义造型，调整眼睛、耳朵、毛色和体型，分享 `.sulook` |
| F4 偏好 | 亮色界面、动作音效、光效、点击短句、贴纸和快捷键 |
| F5 衣橱巡演 | 预览服装专属动作，按 Esc 返回 |
| F6 狐狸与服装 | 导入 `.supack`、预览新模型、切回内置狐狸 |
| F7 检查更新 | 查看版本和更新独立版。Mac 预览包在浏览器下载 |
| F8 衣橱 | 选择服装，试一试各自的专属动作 |
| F9 帮助与反馈 | 导出最近日志、联系作者、查看模型自制教程和本机存储说明 |

![摸肚子](docs/images/belly.png)

## 八套内置装扮

![衣橱和每套衣服的专属动作](docs/images/wardrobe.png)

| 服装 | 专属动作 | 服装 | 专属动作 |
|---|---|---|---|
| 原皮 | 把脉、安心礼 | 冬装 | 抖雪、暖爪 |
| 泳装 | 拨水、踏浪 | 迷彩 | 潜伏、警戒 |
| 救援 | 搜救、报平安 | 乐团 | 指挥、谢幕 |
| 圣诞 | 听铃、平安巡诊 | 旗袍 | 拜年、逗玉坠 |

12 月 25 日开放圣诞装，其他服装也会戴上圣诞帽。农历正月初一自动换旗袍，平时也可以自己选。

## Windows 造型和导入

| 想分享的内容 | 使用入口 | 示例 |
|---|---|---|
| 毛色 | F3 → 毛色方案 → 打开色板文件夹 | [Sea.sucolor](examples/Sea.sucolor) |
| 自定义体型、花纹和配色 | F3 → 造型与体型 → 导出 | `.sulook` |
| 独立模型和服装 | F6 → 导入 | [Luna.supack](examples/SuPacks/Luna.supack) 和 [Lily.supack](examples/SuPacks/Lily.supack) |

## 自己动手

- [给新衣服分组、转换 OBJ 和编写三维模型包](docs/ModelPacks.md)
- [在 Windows 上编译、测试和准备 Release](docs/Updates.md)
- [在 Mac 上构建通用应用和验证解压包](mac/README.md)
- [从旧版搬家，保留设置和造型](docs/Updates.md)

角色灵感来自《明日方舟》的苏苏洛。桌面伙伴项目 [SU-PET](https://github.com/sslbs09/suzuran-pet)。鼠标交互参考了 [cat-cursor](https://github.com/brocketdesign/cat-cursor) 和 [longpaopao-cursor](https://github.com/leaf0329/longpaopao-cursor)。
