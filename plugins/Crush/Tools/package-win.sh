#!/usr/bin/env bash
# Package the Windows VST3 build of crush into a ZIP for manual install.
# Usage: plugins/Crush/Tools/package-win.sh [build-dir] [support-email]
#   build-dir      default: build-win (cross-build, see Windows build notes)
#   support-email  written into README.txt; default: $ODDLY_SUPPORT_EMAIL or support@oddlyfx.com
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
BUILD="${1:-$ROOT/build-win}"
EMAIL="${2:-${ODDLY_SUPPORT_EMAIL:-support@oddlyfx.com}}"
[[ -n "$EMAIL" ]] || { echo "error: pass a support email (arg 2 or ODDLY_SUPPORT_EMAIL)" >&2; exit 1; }

VERSION="$(sed -n 's/^ *VERSION \([0-9.]*\)$/\1/p' "$ROOT/plugins/Crush/CMakeLists.txt" | head -1)"
BUNDLE="$BUILD/plugins/Crush/Crush_artefacts/Release/VST3/crush.vst3"
DLL="$BUNDLE/Contents/x86_64-win/crush.vst3"
[[ -f "$DLL" ]] || { echo "error: no Release Windows build at $BUNDLE" >&2; exit 1; }

# Refuse to ship a binary that needs DLLs a clean Windows 10/11 PC doesn't have.
OBJDUMP="$(command -v llvm-objdump || ls ~/.local/toolchains/llvm-mingw-*/bin/llvm-objdump 2>/dev/null | head -1)"
if [[ -n "$OBJDUMP" ]]; then
    bad="$("$OBJDUMP" -p "$DLL" | sed -n 's/.*DLL Name: //p' \
        | grep -Eiv '^(api-ms-win-crt-.*|advapi32|comctl32|comdlg32|d2d1|d3d11|dbghelp|dcomp|dwmapi|dxgi|gdi32|imm32|kernel32|ole32|oleaut32|shell32|shlwapi|user32|version|wininet|winmm|ws2_32|dwrite|uxtheme|winhttp|crypt32|setupapi)\.dll$' || true)"
    [[ -z "$bad" ]] || { echo "error: crush.vst3 depends on non-system DLLs:" >&2; echo "$bad" >&2; exit 1; }
else
    echo "warning: llvm-objdump not found, skipping DLL dependency check" >&2
fi

OUT="$ROOT/dist"
NAME="oddly-crush-$VERSION-win64"
STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT

mkdir -p "$STAGE/$NAME" "$OUT"
cp -r "$BUNDLE" "$STAGE/$NAME/"
sed -e "s/@VERSION@/$VERSION/g" -e "s/@SUPPORT_EMAIL@/$EMAIL/g" \
    "$ROOT/plugins/Crush/dist/README.txt" | sed 's/$/\r/' > "$STAGE/$NAME/README.txt"
[[ -f "$ROOT/plugins/Crush/dist/guide.pdf" ]] && cp "$ROOT/plugins/Crush/dist/guide.pdf" "$STAGE/$NAME/guide.pdf"

rm -f "$OUT/$NAME.zip"
(cd "$STAGE" && zip -qr -X "$OUT/$NAME.zip" "$NAME")
echo "$OUT/$NAME.zip"
unzip -l "$OUT/$NAME.zip"
