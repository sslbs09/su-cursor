# su-cursor · Android 体验版 41.2.0-preview.7

Android 8.0 及以上　·　arm64-v8a / armeabi-v7a / x86_64

**Neatb**　·　X [@xsxsslbs](https://x.com/xsxsslbs)　·　B 站 **新手星**　·　[1598184627@qq.com](mailto:1598184627@qq.com)

## 在手机上玩

把 `su-cursor-Android.apk` 传到手机，打开文件并按系统提示安装。第一次启动直接进入衣橱。点顶栏 **Language** 可选择简体中文、English、日本語、Français、Español 和 한국어。

| 想做什么 | 操作 |
|---|---|
| 跟着手指跑 | 轻点或划过上方夜景，点右上角的展开按钮进入全屏。再次点按钮或按返回键收起 |
| 换装 | 选择衣服，再点「今日穿搭」旁的两个专属动作。正月初一默认穿旗袍，圣诞装和圣诞帽在 12 月 25 日开放 |
| 导入自己的狐狸 | 进「衣橱 → 模型库 → 导入」，选手机里的模型，或者先试 Luna 和 Lily |
| 学做自己的模型 | 点「衣橱 → 模型库 → 导入 → 自制模型教程」，可离线查看分组、转换和导入步骤 |
| 反馈问题 | 打开「设置 → 帮助与反馈」，点「导出最近日志」，保存到手机，再选择联系方式 |
| 设置更新提醒 | 在「设置」开启「新版本提醒」，有新版时应用内会提示。默认关闭 |
| 下载更新 | 进「设置 → 检查更新」，看到新版本后点「下载更新」 |
| 玩毛线球 | 在「互动」点毛线球，按住球拖动后松手。也可以选小老鼠、羽毛、小鱼或随机 |
| 撒娇 | 在「互动」选择蹭蹭脸、鼻尖轻拱、抱住不放或摸肚子。等狐狸翻过来后，在肚子上轻轻来回划动 |
| 调整大小 | 在「设置」调整大小、玩具比例和入睡时间，或换毛色。向下滚动可以开关连点哈气、闲置玩具、光效和奔跑缩小 |
| 主屏跟手 | 在「桌面」点「预览壁纸」，通过系统预览设为主屏壁纸。点按或滑过主屏空白处，让狐狸追着手指跑。触摸支持取决于桌面启动器 |
| 跨应用陪伴 | 在「桌面」允许显示在其他应用上层，返回后点「开启悬浮宠」。离开应用即可见。可从通知或应用关闭 |

## 悬浮时怎么跟手

日常使用推荐在「桌面 → 悬浮小狐狸」选择 **点按穿透**，保留 **全屏时自动隐藏**。配合主屏动态壁纸可以在主屏跟手，两者一起开启时只显示一只狐狸。

- **全屏网页、视频和游戏**　系统状态栏隐藏时，悬浮宠暂停绘制并让出触摸区域。退出全屏后自动回来。这个开关对下面三种模式都有效。
- **按钮被挡住或点不动**　展开 su-cursor 通知，点「暂时隐藏」彻底移除悬浮窗。用完再点「恢复显示」。没开通知时，在应用的「桌面」页也能操作。手动隐藏会一直保持到你恢复显示或重新启动悬浮宠。
- **网页铺满屏幕但仍显示状态栏**　这类页面可能不会触发自动隐藏。Android 8 至 10 和部分定制系统的全屏识别也可能有差异，可用「暂时隐藏」。

| 模式 | 操作 |
|---|---|
| 点按穿透 | 主屏上的狐狸会跟随壁纸收到的手势。在其他应用里，狐狸不接收点按和滑动。展开通知，点「逗它跑」，收起通知栏，15 秒内从粉圈里的狐狸身上划开。松手或超时自动恢复穿透。停在屏幕中间时，约 3.5 秒后它会跑到一侧 |
| 跟手跑 | 随时从狐狸身上起手，划过屏幕带它跑。轻点狐狸会撒娇。其他区域起手的操作继续交给原应用。没有开启通知时也能用 |
| 手动拖动 | 按住狐狸直接搬到喜欢的位置，松手记住位置。轻点撒娇，原地长按 0.8 秒收起 |

在其他应用里，从狐狸身上发起的互动手势用于逗它玩，不会同时操作下方按钮。普通悬浮窗拿不到其他应用的连续滑动轨迹。su-cursor 只处理自家窗口和壁纸收到的手势，使用系统的点透机制，无需无障碍或录屏权限。部分应用会主动隐藏悬浮窗，或[拒绝被遮挡的点击](https://developer.android.com/reference/android/view/View#attr_android:filterTouchesWhenObscured)。遇到这种情况可用「暂时隐藏」。

熄屏后悬浮宠隐藏，解锁后恢复。应用内玩耍不需要悬浮权限。想换回原壁纸时，在手机壁纸设置中选择原壁纸即可。

## 狐狸与服装

1. 打开「衣橱 → 模型库」。点「导入」可选择手机上的 `.supack` 或旧版 `.foxpack` 文件。想先看看效果，直接选内置离线示例。Luna 是另一只狐狸，Lily 是给原狐狸穿的薄荷绿外套。
2. 点模型名称预览。右侧绿色箭头每次转动四分之一圈，还可以试「抱住不放」和「睡觉」。「使用中」仍标在当前生效的模型上。
3. 点「使用」应用到互动空间、主屏动态壁纸和悬浮宠。想换回来，选「内置狐狸」再点「使用」，或直接在衣橱点一套内置衣服。
4. 想删除副本，先切换到别的模型，再点要移出的模型，选择「移出模型库」并确认。手机中原文件会保留。

<img src="../docs/images/android-library.png" alt="在模型库中预览 Luna，当前使用 Lily" width="285">

模型保存在应用专属目录，单包最多 1 MiB，模型库最多 32 份。相同内容只存一次。卸载前请留好自己的原文件。[模型格式与制作示例](../docs/ModelPacks.md)

手机上打开「设置 → 帮助与反馈 → 自制模型教程」可以直接翻阅[离线图文说明](../docs/Start.html#model)。用电脑制作时，按教程在建模软件里给身体、头部等部件分组，导出三角化 OBJ，运行[转换脚本](../examples/obj-to-supack.py)得到 `.supack` 后传到手机。导入的模型沿用 su-cursor 的动作和骨架规则。

## 遇到问题怎么联系

1. 记下当时的操作和看到的现象。能复现的话，重试一次后打开「设置 → 帮助与反馈」。
2. 点「导出最近日志」，在系统文件选择器中选本机目录，保存 `su-cursor-Android-log.txt`。可以先用文本编辑器看看内容。
3. 通过 [邮箱](mailto:1598184627@qq.com)、[X](https://x.com/xsxsslbs)、B 站 **新手星** 或 [GitHub Issues](https://github.com/sslbs09/su-cursor/issues) 联系 Neatb。附上复现步骤、预期效果、实际现象和相关日志。帮助页可直接复制各渠道信息，日志由你自己发送。

## 数据存在哪儿

设置、模型副本和运行记录都保存在手机的应用专属空间。清除应用数据或卸载会移除这些副本，请留好模型原件。导出的日志保存在你选择的位置。

本地记录最近 80 条启动、悬浮、模型和更新事件的时间、构建号及类别。导出时会附上 Android API 级别、悬浮权限和模式、是否使用导入模型与更新提醒状态。Android 11 及以上还会列出系统最近记录的本应用崩溃、无响应或内存不足等退出类别。日志不含触摸坐标、模型名称、具体路径、账号或其他应用内容，也不会自动上传。

## 检查更新

「新版本提醒」默认关闭。打开后会查询 GitHub 上的安卓版本清单，此后每次回到应用，距离上次自动检查满 24 小时才会再查。同一个新版本只在应用内弹窗提醒一次。选「查看更新」可以查看安装包大小。下载和安装分别由你确认。关闭提醒后，仍能随时手动检查。

从 preview.1 或 preview.2 升级时，先手动安装一次同签名的新版 APK。以后在「设置」顶部点「检查更新」。应用会连接 GitHub，显示可用版本和大小。点「下载更新」，校验通过再点「安装更新」。如果 Android 打开来源设置，允许来自 su-cursor 的安装请求，再返回系统确认页。可以随时取消。覆盖更新保留原有设置与模型。

## 构建 APK

从完整源码根目录运行。需要 Python 3.10+、JDK 17 或更高版本、Android SDK Platform 36、Build Tools 36.0.0 和 NDK 28.2.13676358。`ANDROID_HOME` 指向 SDK，`ANDROID_NDK_HOME` 可覆盖 NDK 目录。

```sh
python android/build.py
```

脚本复用 `su/` 中的三维模型和动作、`mac/` 中与平台无关的播放器、图标、衣橱缩略图及六语词表。运行时不依赖桌面程序。默认在 `android/build/` 生成 `su-cursor-Android.apk` 和配套的 `su-cursor-Android.json`，可以用 `SU_ANDROID_OUT` 指定其他本地输出目录。脚本检查 APK 签名和 16 KiB 对齐。[发布更新步骤](../docs/Updates.md)

首次构建会在输出目录生成本地测试签名。保留 `local-test.p12` 和 `local-test.password` 以便后续覆盖安装，两个文件都不放进源码包或发行附件。自己编译的 APK 使用自己的证书，无法直接覆盖其他签名的副本。参见 [Android 应用签名](https://developer.android.com/studio/publish/app-signing)。

## English

In the wardrobe, open **Models → Import** to choose a local `.supack` or `.foxpack`, or try Luna and Lily offline. Tap a name to preview, use the green arrow to rotate, then tap **Apply**. Select the built-in fox to switch back. The **Remove** button only deletes the local copy of an inactive model.

Install this APK once over an earlier preview. For subsequent releases, use **Settings → Check for updates**. Download the verified build, then confirm installation in Android. This keeps your settings and model library. **Update alerts** are off by default. If enabled, the app checks GitHub for release details when you open it, at most once every 24 hours. You choose when to download and install.

Open **Settings → Help & feedback** to view the offline model guide, copy the author's contact details or save recent logs to a local text file. Settings, model copies and the last 80 event records stay in private app storage. Review the exported text and send it with steps to reproduce the issue if you wish.

Open the APK on your phone and choose **Language** in the header. Tap or slide in the sky to guide the fox. Tap the expand button for full-screen play. **Play** offers toys and gestures. In **Home**, preview the live wallpaper and set it on your home screen for finger tracking where supported by the launcher. Grant overlay permission and tap **Start** for a floating fox.

- **Tap through** is the default. In another app, expand the notification, tap **Play once**, close the shade, and swipe from the pink ring within 15 seconds. Releasing your finger restores tap-through. The fox moves aside after a short rest.
- **Chase** lets you lead the fox by starting a swipe on her. Only that gesture goes to the fox. She cannot follow ordinary swipes in another app.
- **Drag** moves the pet directly. Tap to cuddle or hold for 0.8 seconds to dismiss. You can also stop the overlay from the notification or the app.
