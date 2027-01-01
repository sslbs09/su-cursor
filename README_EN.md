# su-cursor · Sussurro

[简体中文](README.md) · Windows 10 / 11 x64 · macOS 12+ · Android 8+ · 41.2.0

Sussurro follows the pointer, trots as you speed up and curls up to sleep when you take a break.

**Neatb** · X [@xsxsslbs](https://x.com/xsxsslbs) · Bilibili **新手星** · [1598184627@qq.com](mailto:1598184627@qq.com)

## Help, custom models and updates

Press **F9** inside desktop settings or open **Settings → Help & feedback** on Android. Export the recent log, review the TXT and attach it to an email with the steps that led to the problem. You can also [report an issue](https://github.com/sslbs09/su-cursor/issues). The app keeps settings, imported models and recent events on this device. It never sends the log for you.

Update alerts are off by default. If enabled, the standalone desktop app checks GitHub at startup and Android checks when opened, at most once every 24 hours. Downloads require confirmation. To check manually, use **F7** on desktop or **Settings → Check for updates** on Android.

To try your own model, press **F6** or open the model library in the Android wardrobe. Import a .supack file and preview it before applying. Try the [star accessory](examples/Star.supack) or follow the [illustrated guide in Chinese](docs/Start.html) to convert a grouped OBJ. Custom models share the existing four-legged movement and tail.

## Android 8.0 and later

Open `su-cursor-Android.apk`, then tap **Language** in the header. Slide a finger across the sky to lead the fox, or try toys and gestures under **Play**. **Home** offers live wallpaper and an optional floating pet. With both running, the fox follows touches on supported launchers. In other apps, taps pass through by default. The fox hides when a fullscreen page hides the status bar. If a button is blocked, tap **Hide** in the notification, then **Show** when you are done. Tap **Play once** in the notification and swipe from the fox to lead her until you lift your finger. [Android quick start and build](android/README.md)

Open **Models → Import** in the wardrobe to preview local models and outfits, or try Luna and Lily offline. Use **Settings → Check for updates** to download a new build and confirm installation in Android.

## macOS 12+ · Apple silicon and Intel

[**Download the Universal preview**](https://github.com/sslbs09/su-cursor/releases/latest/download/su-cursor-macOS-Universal.zip) · [Quick start and native build](mac/README.md)

Move `su-cursor.app` to Applications and open it. The five-page settings panel opens on first launch. Click the pink **S** in the menu bar to reopen it, or use **Language** to change languages. Press **F2 → Desktop toys** to try the ball, mouse, feather or fish. Use **F6** to preview Luna or Lily before applying the model. The local preview uses a test certificate, has not been notarized by Apple and downloads updates through your browser.

![Mac panel and C++ model preview in WebKit](docs/images/mac-toys.png)

## Windows 10 / 11 x64

![Follow settings](docs/images/follow-en.png)

[**Download for Windows x64**](https://github.com/sslbs09/su-cursor/releases/latest/download/su-cursor-Windows-x64.zip) · [Releases](https://github.com/sslbs09/su-cursor/releases/latest)

Extract `su-cursor-Windows-x64.zip` into a writable folder. Start `su-cursor.exe`. Left-click the fox in the system tray for settings, middle-click to pause or resume, or right-click to access the menu and Exit.

Choose **Language** in the upper left, or press **Ctrl + L** in settings. The built-in options are 简体中文, 日本語, 한국어, English, Français and Español. Auto follows the system.

- **F1** adjusts follow distance, response, size, opacity, naps and full-screen behavior.
- **F2** opens Play & toys. Select Snug hug and keep the pointer still. Move to release. For Belly rub, wait for the roll and stroke gently without pressing a button. Clicks still reach the window underneath.
- **F3** lets you save up to 24 personal looks. Use `.sulook` for a look or `.sucolor` for a fur palette.
- **F4** controls appearance, effects, sound, click messages, stickers and preferences.
- **F5** previews outfit actions. Press Esc to leave the show.
- **F6** opens the model library. **F7** checks for updates on GitHub.
- **F8** opens Wardrobe. Select a portrait to equip an outfit or choose one of its two signature actions.

![Wardrobe](docs/images/wardrobe-en.png)

The Christmas outfit opens on December 25. The qipao is available all year and becomes the default on the first day of the Lunar New Year.

![Play and toys](docs/images/play-en.png)

## Windows model packs and updates

![Model library](docs/images/library-en.png)

In settings, press **F6**. Import `Examples/Luna.supack` for a new fox or `Examples/Lily.supack` for a new outfit. Click the preview to rotate, press Space to change pose and choose **Apply**. Switch to **Built-in fox** to restore your previous selection. The library accepts 32 packs. Removing a pack leaves your original file intact.

Older model, look and palette files still open in their respective tools. When bringing over an older installation, copy your settings into a separate folder first. Rename the old settings file to `su-cursor.ini` and the matching translation to `su-cursor.ini.lang.txt`.

Press **F7** for stable releases from `sslbs09/su-cursor`. Choose **Download and install** to verify the package and restart. Settings, palettes and models stay in their folders. For a manual migration, exit via the tray and bring along `su-cursor.ini`, `su-cursor.ini.lang.txt`, `SuColors` and `SuPacks`.

[Model format and OBJ conversion](docs/ModelPacks.md) · [Building and release packaging](docs/Updates.md)
