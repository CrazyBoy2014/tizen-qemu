#!/bin/bash

set -e  # Exit on any error

LOCAL_LIBS_DIR="$(dirname "$(dirname "$(realpath "$0")")")"
PREFIX_DIR="${LOCAL_LIBS_DIR}/prefix"
SCRIPT_DIR="${LOCAL_LIBS_DIR}/scripts"
PACKAGE_NAME="11.0-libav-dev_10.3.8_ubuntu-64.zip"

# Create prefix directory
[ ! -d "${PREFIX_DIR}" ] || rm -r "${PREFIX_DIR}"
mkdir -p "${PREFIX_DIR}"

# Unzip to prefix directory (quiet mode)
echo "Extracting to ${PREFIX_DIR}..."
unzip -q -o "${SCRIPT_DIR}/${PACKAGE_NAME}" -d "${PREFIX_DIR}"

# Move contents of data directory to prefix
if [ -d "${PREFIX_DIR}/data" ]; then
    mv "${PREFIX_DIR}/data/"* "${PREFIX_DIR}/" 2>/dev/null || true
    rmdir "${PREFIX_DIR}/data" 2>/dev/null || true
fi

# Remove -x from install.sh shebang to make it quieter
sed -i '1s|^#!/bin/sh -xe|#!/bin/sh -e|' "${PREFIX_DIR}/install.sh"

# Run install.sh with INSTALLED_PATH set
echo "Running install.sh..."
INSTALLED_PATH="${PREFIX_DIR}" "${PREFIX_DIR}/install.sh"

# Copy libx264.so.142
cp "${SCRIPT_DIR}/libx264.so.142" "${PREFIX_DIR}/lib/"

echo "Done! Package extracted to ${PREFIX_DIR}"
