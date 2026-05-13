#!/usr/bin/env bash
set -euo pipefail

# --------------------------- 1. Path Settings ----------------------------
# Set 4 basic paths (WORK_ROOT, OUT_DIR, BUNDLE_DIR, BIN_PATH)
SCRIPT_PATH="$(realpath "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
WORK_ROOT="$(realpath "$SCRIPT_DIR/..")"
[ -d "$WORK_ROOT" ] || { echo "$WORK_ROOT not found"; exit 1; }

OUT_DIR="$WORK_ROOT/build/qemu-bundle/qemu"
BUNDLE_DIR="$WORK_ROOT/portable"
DLL_DIR="$WORK_ROOT/portable/mingw64/bin"
BIOS_DIR="$WORK_ROOT/portable/bios"

BIN_NAME="qemu-system-x86_64.exe"
BIN_NAME_AFTER="emulator-x86_64.exe"
BIN_PATH="$OUT_DIR/$BIN_NAME"

# -------------------------- 2. Check & Create ---------------------------
[ -d "$OUT_DIR" ] || { echo "$OUT_DIR not found"; exit 1; }
rm -rf $BUNDLE_DIR
mkdir -p $BUNDLE_DIR
mkdir -p $DLL_DIR
mkdir -p $BIOS_DIR
echo "Initializing $BUNDLE_DIR"
echo

# ---------------------------- 3. Copy Binary -----------------------------
cp -L "$BIN_PATH" "$BUNDLE_DIR/$BIN_NAME_AFTER"
echo "Copied binary: $BIN_PATH"

# ----------------------------- 4. Copy bios ------------------------------
FILES=(
    "bios-256k.bin"
    "efi-e1000.rom"
    "efi-virtio.rom"
    "kvmvapic.bin"
    "linuxboot_dma.bin"
    "vgabios-stdvga.bin"
    "vgabios-virtio.bin"
)

# Copy each file from FILES array if it exists
for file_name in "${FILES[@]}"; do
    src_path="$OUT_DIR/share/$file_name"
    if [ -f $src_path ]; then
        cp -rL $src_path "$BIOS_DIR/"
        echo "Bundled bios: $src_path"
    else
        echo "Warning: bios $src_path not found, skipping"
    fi
done

# ----------------------- 5. Copy DLLs using ntldd ------------------------
ntldd -R $BIN_PATH \
  | grep -i "mingw64\\\\bin" \
  | awk '{print $3}' \
  | sort -u \
  | while IFS= read -r winpath; do
      unixpath="$(cygpath "$winpath")"
      echo "Bundled dll: $unixpath"
      cp -u "$unixpath" "$DLL_DIR"
    done

# ------------------------ 6. Write launch scripts ------------------------
echo "Copying launch scripts..."
cp "$SCRIPT_DIR/launch.ps1" $BUNDLE_DIR;
echo "Copied launch script: launch.ps1"

echo
echo "Finished. Please check $BUNDLE_DIR"