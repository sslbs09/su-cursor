#!/bin/bash
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/.." && pwd)"
mkdir -p "$root/build"
dest="$(mktemp -d "$root/build/mac.XXXXXX")"
stage="$dest/stage"
bundle="$stage/su-cursor.app"
app="$bundle/Contents"
zip="$dest/su-cursor-macOS-Universal.zip"
mkdir -p "$app/MacOS" "$app/Resources" "$stage/Examples"
cp "$here/Info.plist" "$app/Info.plist"
cp "$here/Su.icns" "$here/Mark.png" "$here"/Look[0-7].png "$here"/Panel.{html,css,js} "$here/Labels.js" "$app/Resources/"
if [[ -n "${SU_NOTARY_PROFILE:-}" && -z "${SU_SIGN_IDENTITY:-}" ]]; then
    echo "Set SU_SIGN_IDENTITY to your Developer ID Application identity for notarization." >&2
    exit 2
fi
cp "$here/README.md" "$stage/README.md"
cp "$root/examples/SuPacks/"{Lily,Luna}.supack "$stage/Examples/"
cd "$dest"
export MACOSX_DEPLOYMENT_TARGET=12.0
compiler=(xcrun --sdk macosx clang++ -std=c++17 -O2 -ffp-contract=off "-I$root/su")
"${compiler[@]}" "$here/CoreTest.cpp" -o "$dest/CoreTest"
"$dest/CoreTest" "$stage/Examples/Luna.supack" "$stage/Examples/Lily.supack"
# Optional release updater. The offline/local build has no third-party runtime.
updater=()
if [[ -n "${SU_SPARKLE_ROOT:-}" ]]; then
    [[ -n "${SU_NOTARY_PROFILE:-}" && "$SU_SPARKLE_ROOT" = /* ]] || {
        echo "Set an absolute SU_SPARKLE_ROOT, SU_SIGN_IDENTITY and SU_NOTARY_PROFILE." >&2
        exit 2
    }
    framework="$SU_SPARKLE_ROOT/Sparkle.framework"
    if [[ ! -d "$framework" ]]; then
        framework="$SU_SPARKLE_ROOT/Sparkle.xcframework/macos-arm64_x86_64/Sparkle.framework"
    fi
    tool="$SU_SPARKLE_ROOT/bin/sign_update"
    test -x "$tool"
    pub=$("$SU_SPARKLE_ROOT/bin/generate_keys" -p)
    [[ "$pub" =~ ^[a-zA-Z0-9+/]{43}=$ ]] || exit 2
    /usr/bin/codesign --verify --strict --deep "$framework"
    /usr/bin/lipo "$framework/Sparkle" -verify_arch arm64 x86_64
    frameworkVersion=$(/usr/bin/plutil -extract CFBundleShortVersionString raw -o - "$framework/Resources/Info.plist")
    [[ "$frameworkVersion" =~ ^2\.([0-9]+)\.([0-9]+)$ ]] || exit 2
    (( BASH_REMATCH[1] > 11 || (BASH_REMATCH[1] == 11 && BASH_REMATCH[2] >= 2) )) || exit 2
    mkdir -p "$app/Frameworks"
    /usr/bin/ditto "$framework" "$app/Frameworks/Sparkle.framework"
    for license in "$SU_SPARKLE_ROOT"/LICENSE* "$SU_SPARKLE_ROOT"/License*; do
        if [[ -f "$license" ]]; then cp "$license" "$app/Resources/Sparkle-LICENSE.txt";break;fi
    done
    test -s "$app/Resources/Sparkle-LICENSE.txt"
    /usr/bin/codesign --force --options runtime --timestamp --sign "$SU_SIGN_IDENTITY" "$app/Frameworks/Sparkle.framework"
    /usr/bin/plutil -insert SUFeedURL -string 'https://github.com/sslbs09/su-cursor/releases/latest/download/appcast.xml' "$app/Info.plist"
    /usr/bin/plutil -insert SUPublicEDKey -string "$pub" "$app/Info.plist"
    /usr/bin/plutil -insert SUEnableAutomaticChecks -bool NO "$app/Info.plist"
    /usr/bin/plutil -insert SUAllowsAutomaticUpdates -bool NO "$app/Info.plist"
    for opt in SUVerifyUpdateBeforeExtraction SURequireSignedFeed SURequireFeedBundleIdentifier; do
        /usr/bin/plutil -insert "$opt" -bool YES "$app/Info.plist"
    done
    updater=(-DSU_SPARKLE "-F$app/Frameworks" -framework Sparkle -Wl,-rpath,@executable_path/../Frameworks)
fi
"${compiler[@]}" ${updater[@]+"${updater[@]}"} -fblocks -fno-objc-arc -arch arm64 -arch x86_64 \
    "$here/Su.mm" -framework AppKit -framework Foundation -framework WebKit -framework Carbon \
    -framework CoreGraphics -framework CoreAudio -framework ServiceManagement -o "$app/MacOS/su-cursor"
/usr/bin/plutil -lint "$app/Info.plist"
/usr/bin/lipo "$app/MacOS/su-cursor" -verify_arch arm64 x86_64
/usr/bin/lipo -archs "$app/MacOS/su-cursor"
if [[ -n "${SU_SIGN_IDENTITY:-}" ]]; then
    /usr/bin/codesign --force --options runtime --timestamp --sign "$SU_SIGN_IDENTITY" "$bundle"
else
    /usr/bin/codesign --force --sign - "$bundle"
fi
/usr/bin/codesign --verify --deep --strict --verbose=2 "$bundle"
if [[ -n "${SU_NOTARY_PROFILE:-}" ]]; then
    /usr/bin/ditto -c -k --keepParent "$bundle" "$dest/submit.zip"
    xcrun notarytool submit "$dest/submit.zip" --keychain-profile "$SU_NOTARY_PROFILE" --wait --output-format plist > "$dest/notary.plist"
    [[ "$(/usr/bin/plutil -extract status raw -o - "$dest/notary.plist")" == Accepted ]]
    xcrun stapler staple "$bundle"
    xcrun stapler validate "$bundle"
fi
/usr/bin/ditto -c -k --norsrc --noextattr "$stage" "$zip"
/usr/bin/ditto -x -k "$zip" "$dest/check"
copy="$dest/check/su-cursor.app"
/usr/bin/codesign --verify --deep --strict --verbose=2 "$copy"
test -x "$copy/Contents/MacOS/su-cursor"
"$copy/Contents/MacOS/su-cursor" --self-test
if [[ -n "${SU_NOTARY_PROFILE:-}" ]]; then
    xcrun stapler validate "$copy"
    /usr/sbin/spctl --assess --type execute --verbose=2 "$copy"
fi
if [[ -n "${SU_SPARKLE_ROOT:-}" ]]; then
    version=$(/usr/bin/plutil -extract CFBundleVersion raw -o - "$app/Info.plist")
    test "$version" = "$(/usr/bin/plutil -extract CFBundleShortVersionString raw -o - "$app/Info.plist")"
    signature=$("$tool" -p "$zip")
    "$tool" --verify "$zip" "$signature"
    feed="$dest/appcast.xml"
    /bin/bash "$here/feed.sh" "$version" "$(/usr/bin/stat -f '%z' "$zip")" "$signature" > "$feed"
    "$tool" "$feed"
    "$tool" --verify "$feed"
    /usr/bin/shasum -a 256 "$feed"
fi
/usr/bin/shasum -a 256 "$zip"
printf '%s\n' "$bundle" "$zip"
