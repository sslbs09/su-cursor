# 从 GitHub 更新 su-cursor

设置、模型和日志留在设备上。新版本提醒默认关闭，电脑端在独立版设置里按 **F9** 切换。启用后在启动时向 GitHub 查询版本，每 24 小时最多自动查一次。可随时手动检查。下载由你确认。[导出日志与常见问题](FAQ.md)

## Android

在 **设置 → 检查更新** 查看新版本，确认下载后由 Android 系统询问是否安装。如果原应用还没有检查更新入口，请先手动安装新版 APK。「新版本提醒」默认关闭。开启后会检查一次 GitHub，后续回到应用时距上次自动检查满 24 小时才再查。应用内提醒不触发下载。

发布安卓更新时按以下步骤操作。

1. 在 [AndroidManifest.xml](../android/AndroidManifest.xml) 递增 `versionCode`、修改 `versionName`。包名保持 `studio.neatb.sucursor`。保管好签名文件与密码，使用与旧版相同的签名证书。
2. 运行 [安卓构建脚本](../android/README.md)。把同一次构建的 `su-cursor-Android.apk` 和 `su-cursor-Android.json` 一起放到 `sslbs09/su-cursor` 的正式 Release，并将其指定为 Latest。保留原文件名。只更新桌面版时，也请在新的 Latest 中附带当前可用的安卓文件对。
3. 在上一版安卓应用中点「检查更新」。检查显示的版本、文件大小，验证取消后仍可继续使用。重新检查并完成系统确认，打开应用核对语言、衣橱和模型库。

更新源使用 [GitHub Latest 附件地址](https://docs.github.com/en/repositories/releasing-projects-on-github/linking-to-releases)。清单包含包名、版本号、版本名称、文件名、大小和 SHA-256。客户端下载地址固定在本仓库。客户端核对实际 APK 与清单及本机签名证书，拒绝降级、签名不同或内容不一致的文件。若公开附件返回 404，界面提示暂时没有可用的安卓发行包。

## macOS

在独立版设置里按 **F7**，或点菜单栏 **S → 检查更新**。本地预览版确认后用浏览器下载对应版本的 `su-cursor-macOS-Universal.zip`，退出旧版，再替换「应用程序」中的副本。偏好和模型单独保存。

启用 Sparkle 的分发构建通过用户确认完成应用内安装。发布者需要准备 Developer ID、公证配置和更新签名钥匙串，并把签过名的 `appcast.xml` 与对应 ZIP 一起放进正式发行。详见 [原生编译和校验](../mac/README.md)。

## Windows 使用者

在设置里按 **F7**，或右键托盘里的小狐狸，选 **检查更新**。独立版会显示当前版本号。看到新版本后，点 **下载并安装**。程序会校验压缩包，正常退出旧版并启动新版。桌宠联动时请先切换到独立版进行更新。

更新时只替换 `su-cursor.exe`。自己的 `su-cursor.ini`、`su-cursor.ini.lang.txt`、`SuPacks`、`SuColors` 和导出的造型都留在原处。更新程序仅在你打开检查窗口时运行。

| 看到的提示 | 可以怎么做 |
|---|---|
| 已是最新版本 | 直接关闭窗口 |
| 还没有可用的公开版本 | 等作者发布正式版后再按 F7 |
| 无法连接 GitHub | 检查网络后点「重新检查」 |
| 发布包校验失败 | 等作者重新发布完整文件后再检查 |
| 已恢复旧版本 | 新程序没有正常启动，当前使用的仍是原来的版本 |

## 从旧版迁移

首个公开版本统一编号为 **1.0**。如果桌面测试版显示的数字比 1.0 大，需要手动切换一次。

- Windows 先从托盘正常退出，再解压新包。已使用 `su-cursor.exe` 的用户只需将新版程序复制到原目录，保留原来的设置文件、模型和色板。
- macOS 先退出程序，再用新版 `su-cursor.app` 替换旧版。
- Android 可在「设置 → 检查更新」安装，或下载同签名的 APK 直接覆盖。

### 从 FoxCursor 迁移

1. 若打开了开机启动，先在旧版关闭。右键托盘图标，正常退出。把新版本解压到一个新文件夹。
2. 想沿用旧设置时，将旧目录中的 `FoxCursor.ini` 复制为新目录的 `su-cursor.ini`，替换新包里的初始配置。自定义翻译文件同样复制为 `su-cursor.ini.lang.txt`。原文件留在旧目录。
3. 有自定义模型或色板时，将 `FoxPacks`、`FoxColors` 复制到新目录，分别命名为 `SuPacks`、`SuColors`。已有新版文件夹的用户沿用新名称即可。保留文件夹内原有的文件名。
4. 启动 `su-cursor.exe`，左键托盘小狐狸，在 F3 检查造型，在 F6 确认使用中的模型。需要开机启动时重新开启。

新示例和随包说明可以从新版 ZIP 的 `Examples` 和 `Readme.txt` 单独取出。

## 发布者

Windows 独立版读取 `sslbs09/su-cursor` 的最新正式发布。版本号来自 [su.rc](../su/update/su.rc) 的 `FILEVERSION`。补丁号为零时省略最后一段，例如 `v1.0`。修订版使用三段，例如 `v1.0.1`。请同步调整资源里的文件版本和产品版本。

在 Windows x64 上使用 MinGW-w64 的 g++ 和 windres，更新窗口用系统 .NET Framework 4.8 的 C# 编译器生成。下面的命令在源码根目录执行。

```powershell
$build = Join-Path $PWD ("build\su-" + (Get-Date -Format yyyyMMdd-HHmmss))
.\su\build.ps1 -Hardware -OutputRoot $build
.\su\check-panel.ps1 -BuildRoot $build
.\su\check-packs.ps1 -BuildRoot $build
.\su\update\test.ps1 -BuildRoot $build
```

把同一次构建生成的两个文件作为 Release 附件，保留下面的文件名。

| 文件 | 用途 |
|---|---|
| `su-cursor-Windows-x64.zip` | 用户下载的便携包，也是更新器校验和读取的压缩包 |
| `su-cursor-Windows-x64.json` | 备用版本清单，包含标签、固定下载地址、包大小和 SHA-256 |

1. 在仓库的 Releases 创建草稿，标签与资源中的版本一致。
2. 上传上表两个文件。修改过 ZIP 就重新构建，确保清单里的大小和摘要对应最终文件。
3. 在测试文件夹解压，打开 F6，分别导入 `Examples` 里的 Luna 和 Lily。旋转、试姿势，切回内置狐狸后重启。
4. 发布为正式版并指定为 Latest。首次发布后用 F7 验证能够取得当前版本。后续发布再从上一个使用 `su-cursor.exe` 的正式版更新，重新打开设置，检查版本和个人配置。

程序先请求 [GitHub 最新正式发行版接口](https://docs.github.com/en/rest/releases/releases#get-the-latest-release)。遇到限流响应时从同一仓库的 [最新发行版附件地址](https://docs.github.com/en/repositories/releasing-projects-on-github/linking-to-releases) 读取 JSON。两条路径使用同一套版本、文件名、地址、大小、SHA-256 和 Windows 产品版本检查。

更新器按固定文件名取出 ZIP 根目录的主程序。安装使用同一目录下的 `.su-cursor-update` 作准备，保存一份 `Previous.exe`。新进程退出或启动失败时恢复旧程序。长时间未响应且进程仍在运行时，更新器会停止自动替换，保留备份供排查。
