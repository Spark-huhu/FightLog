#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
stage=$(mktemp -d /private/tmp/replaylab.XXXXXX)
app="$stage/FightLog 预览.app/Contents"
mkdir -p "$app/MacOS" "$app/Resources"
cat > "$app/Info.plist" <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>FightLogPreview</string>
<key>CFBundleIdentifier</key><string>local.spark.FightLogPreview</string>
<key>CFBundleName</key><string>FightLog 预览</string>
<key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>0.3</string>
<key>CFBundleVersion</key><string>3</string>
<key>LSMinimumSystemVersion</key><string>13.0</string>
<key>NSHighResolutionCapable</key><true/>
</dict></plist>
PLIST
mkdir -p release
cp assets/fightlog-rec.png "$app/Resources/logo.png"
swiftc -target arm64-apple-macos13.0 -module-cache-path /private/tmp/sf6-swift-cache -parse-as-library -O mac/Demo.swift mac/Preview.swift -o "$app/MacOS/FightLogPreview"
codesign --force --sign - "$stage/FightLog 预览.app"
ditto "$stage/FightLog 预览.app" "release/FightLog 预览.app"
codesign --verify "release/FightLog 预览.app"
