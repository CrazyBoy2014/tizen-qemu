#!/bin/bash

set -e  # Exit on any error

LOCAL_LIBS_DIR="$(dirname "$(dirname "$(realpath "$0")")")"
PREFIX_DIR="${LOCAL_LIBS_DIR}/prefix"
SCRIPT_DIR="${LOCAL_LIBS_DIR}/scripts"
DEV_PACKAGE_NAME="11.0-libav-dev_10.3.8_windows-64.zip"
LIB_PACKAGE_NAME="11.0-libav_10.3.8_windows-64.zip"

# Create prefix directory
[ ! -d "${PREFIX_DIR}" ] || rm -r "${PREFIX_DIR}"
mkdir -p "${PREFIX_DIR}"

# Unzip to prefix directory (quiet mode)
echo "Extracting to ${PREFIX_DIR}..."
unzip -q -o "${SCRIPT_DIR}/${DEV_PACKAGE_NAME}" -d "${PREFIX_DIR}"

# Move contents of data directory to prefix
if [ -d "${PREFIX_DIR}/data" ]; then
    mv "${PREFIX_DIR}/data/"* "${PREFIX_DIR}/" 2>/dev/null || true
    rmdir "${PREFIX_DIR}/data" 2>/dev/null || true
fi

# Fix install.BAT script (use INSTALLED_PATH instead of PC_PATH for prefix)
sed -i 's/prefix=!PC_PATH!/prefix=!INSTALLED_PATH!/' "${PREFIX_DIR}/install.BAT"

# Run install.BAT with INSTALLED_PATH set
echo "Running install.BAT..."
# Convert to Windows path for CMD
PREFIX_DIR_WIN=$(cygpath -w "${PREFIX_DIR}")
export INSTALLED_PATH="${PREFIX_DIR_WIN}"
cd "${PREFIX_DIR}"
cmd //c install.BAT

# Move include files from data/include to prefix/include after install.BAT
if [ -d "${PREFIX_DIR}/data/include" ]; then
    echo "Moving include files from data/include to prefix/include..."
    mkdir -p "${PREFIX_DIR}/include"
    mv "${PREFIX_DIR}/data/include/"* "${PREFIX_DIR}/include/" 2>/dev/null || true
    rmdir "${PREFIX_DIR}/data/include" 2>/dev/null || true
    rmdir "${PREFIX_DIR}/data" 2>/dev/null || true
fi

# Extract LIB_PACKAGE_NAME and copy only *.dll files to prefix/lib/
echo "Extracting DLL files from ${LIB_PACKAGE_NAME}..."
LIB_TEMP_DIR=$(mktemp -d)
unzip -q -o "${SCRIPT_DIR}/${LIB_PACKAGE_NAME}" -d "${LIB_TEMP_DIR}"
find "${LIB_TEMP_DIR}" -name "*.dll" -exec cp {} "${PREFIX_DIR}/lib/" \;
rm -rf "${LIB_TEMP_DIR}"

# Copy libx264.so.142
cp "${SCRIPT_DIR}/libx264-148.dll" "${PREFIX_DIR}/lib/"

echo "Done! Package extracted to ${PREFIX_DIR}"
