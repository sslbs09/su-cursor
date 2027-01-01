#!/bin/bash
# Called before sign_update inserts the feed signature. Never edit the XML
# after signing. The artifact URL always matches this version, not "latest".
set -euo pipefail
[[ $# == 3 ]] || exit 2
version="$1"
size="$2"
signature="$3"
[[ "$version" =~ ^[0-9]+\.[0-9]+(\.[0-9]+)?$ ]] || exit 2
[[ "$size" =~ ^[1-9][0-9]*$ ]] || exit 2
[[ "$signature" =~ ^[a-zA-Z0-9+/]{86}==$ ]] || exit 2
cat <<XML
<?xml version="1.0" encoding="utf-8"?>
<rss version="2.0" xmlns:sparkle="http://www.andymatuschak.org/xml-namespaces/sparkle">
  <channel>
    <title>su-cursor</title>
    <sparkle:bundleIdentifier>studio.neatb.su-cursor</sparkle:bundleIdentifier>
    <item>
      <title>su-cursor $version</title>
      <sparkle:version>$version</sparkle:version>
      <sparkle:shortVersionString>$version</sparkle:shortVersionString>
      <sparkle:minimumSystemVersion>12.0</sparkle:minimumSystemVersion>
      <enclosure url="https://github.com/sslbs09/su-cursor/releases/download/v$version/su-cursor-macOS-Universal.zip" length="$size" type="application/octet-stream" sparkle:edSignature="$signature"/>
    </item>
  </channel>
</rss>
XML
