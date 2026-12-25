#!/bin/sh
# IPA sem SDK da Apple: clang + ld64.lld + stubs .tbd. Precisa: npm install --prefix ./z 7z-wasm
set -e
rm -rf build Payload; mkdir -p build/sdk Payload/MetalDurango.app
T=arm64-apple-ios15.0
clang -target $T -ffreestanding -fno-stack-protector -fno-objc-arc -O2 -w -c app.m -o build/app.o

NM=""
for candidate in \
  "$(command -v llvm-nm 2>/dev/null || true)" \
  /usr/bin/llvm-nm* \
  /usr/lib/llvm-*/bin/llvm-nm \
  /opt/homebrew/opt/llvm/bin/llvm-nm \
  /usr/local/opt/llvm/bin/llvm-nm; do
  if [ -n "$candidate" ] && [ -x "$candidate" ]; then
    NM="$candidate"
    break
  fi
done
[ -z "$NM" ] && NM="$(xcrun --find llvm-nm 2>/dev/null || command -v nm || true)"
[ -z "$NM" ] && { echo "[ERRO] llvm-nm/nm nao encontrado"; exit 1; }

LD=""
for candidate in ld64.lld ld64.lld-19 ld64.lld-18 ld64.lld-17; do
  if command -v "$candidate" >/dev/null 2>&1; then
    LD="$(command -v "$candidate")"
    break
  fi
done
[ -z "$LD" ] && { echo "[ERRO] ld64.lld nao encontrado"; exit 1; }

echo "NM=$NM"
echo "LD=$LD"

U=$("$NM" -u build/app.o | awk '{print $NF}')
tbd() { printf -- "--- !tapi-tbd\ntbd-version: 4\ntargets: [ arm64-ios ]\ninstall-name: '%s'\nexports:\n  - targets: [ arm64-ios ]\n    symbols: [ %s ]\n...\n" "$2" "$(echo $3 | sed 's/ /, /g')" > build/sdk/$1.tbd; }
pick() { echo "$U" | grep -E "$1" | tr '\n' ' ' | sed 's/ $//'; }
F=/System/Library/Frameworks
tbd objc /usr/lib/libobjc.A.dylib "$(pick '^_(objc_|class_|sel_)')"
tbd Metal $F/Metal.framework/Metal "_MTLCreateSystemDefaultDevice"
tbd UIKit $F/UIKit.framework/UIKit "_UIApplicationMain"
tbd MetalKit $F/MetalKit.framework/MetalKit "_MTKTextureLoaderOptionSRGB"
tbd WebKit $F/WebKit.framework/WebKit "_WKErrorDomain"
tbd Foundation $F/Foundation.framework/Foundation "_NSLog"
tbd System /usr/lib/libSystem.B.dylib "$(echo "$U" | grep -vE '^_(objc_|class_|sel_|MTLCreate|UIApplicationMain)' | tr '\n' ' ' | sed 's/ $//') dyld_stub_binder"
"$LD" -arch arm64 -platform_version ios 15.0 17.0 -o Payload/MetalDurango.app/MetalDurango build/app.o \
  build/sdk/System.tbd build/sdk/objc.tbd -needed_library build/sdk/Metal.tbd -needed_library build/sdk/UIKit.tbd \
  -needed_library build/sdk/MetalKit.tbd -needed_library build/sdk/WebKit.tbd -needed_library build/sdk/Foundation.tbd -adhoc_codesign
cat > Payload/MetalDurango.app/Info.plist <<'P'
<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0"><dict>
<key>CFBundleExecutable</key><string>MetalDurango</string><key>CFBundleIdentifier</key><string>local.metaldurango</string>
<key>CFBundleName</key><string>MetalDurango</string><key>CFBundlePackageType</key><string>APPL</string>
<key>CFBundleShortVersionString</key><string>0.14</string><key>CFBundleVersion</key><string>14</string>
<key>CFBundleSupportedPlatforms</key><array><string>iPhoneOS</string></array><key>MinimumOSVersion</key><string>15.0</string>
<key>LSRequiresIPhoneOS</key><true/><key>UIDeviceFamily</key><array><integer>1</integer><integer>2</integer></array>
<key>UILaunchScreen</key><dict/>
<key>NSAppTransportSecurity</key><dict><key>NSAllowsArbitraryLoads</key><true/></dict>
</dict></plist>
P
python3 build.py
zip -qr build/MetalDurango.ipa Payload
