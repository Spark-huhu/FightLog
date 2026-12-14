#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
stage=$(mktemp -d /private/tmp/replaylab.XXXXXX)
app="$stage/街霸回放模拟器.app/Contents"
mkdir -p "$app/MacOS" "$app/Resources"
cat > "$app/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>ReplayLab</string>
<key>CFBundleIdentifier</key><string>local.spark.ReplayLab</string>
<key>CFBundleName</key><string>街霸回放模拟器</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>0.3</string>
<key>CFBundleVersion</key><string>3</string>
<key>LSMinimumSystemVersion</key><string>13.0</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
ffmpeg -v error -y -f lavfi -i 'testsrc2=s=640x360:r=10:d=34' -f lavfi -i 'color=c=0x182037:s=640x360:r=10:d=34,drawgrid=w=44:h=32:t=2:c=0x729ad0,drawbox=x=174:y=115:w=292:h=130:color=0x131725:t=fill,drawbox=x=188:y=130:w=264:h=38:color=0x31dcaf:t=fill,drawbox=x=188:y=183:w=264:h=38:color=0xc2d3f4:t=fill' -filter_complex "[0][1]overlay=enable='between(t,22,22.8)+gte(t,29)'" -c:v libx264 -pix_fmt yuv420p -preset fast "$app/Resources/demo.mp4"
swiftc -target arm64-apple-macos13.0 -module-cache-path /private/tmp/sf6-swift-cache -parse-as-library -O -import-objc-header mac/scan.h mac/Lab.swift -o "$app/MacOS/ReplayLab"
codesign --force --sign - "$stage/街霸回放模拟器.app"
ditto "$stage/街霸回放模拟器.app" "release/街霸回放模拟器.app"
codesign --verify "release/街霸回放模拟器.app"
