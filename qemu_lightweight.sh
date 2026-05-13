#!/bin/bash
# Quick QEMU Development Script
# Usage: ./qemu_lightweight.sh

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

print_status() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Hardcoded Ubuntu ISO path
UBUNTU_ISO="/home/reyadath-ullah/Desktop/ubuntu-24.04.3-desktop-amd64.iso"
BUILD_DIR="build"

# Check if ISO file exists
if [ ! -f "$UBUNTU_ISO" ]; then
    print_error "Ubuntu ISO file not found: $UBUNTU_ISO"
    exit 1
fi

print_status "Quick development cycle starting..."

# Quick incremental build
print_status "Building QEMU (incremental)..."
cd "$BUILD_DIR"
make -j$(nproc)

print_success "Build completed!"

# Verify VirGL support
print_status "Verifying VirGL support..."
if ./qemu-system-x86_64 -device help | grep -q "virtio-vga-gl"; then
    print_success "VirGL support verified"
else
    print_error "VirGL support not found"
    exit 1
fi

# Quick test with live Ubuntu
print_status "Booting Ubuntu live with VirGL..."
print_status "Close QEMU window to return to terminal"

./qemu-system-x86_64 \
    -m 2G \
    -smp 2 \
    -enable-kvm \
    -cdrom "$UBUNTU_ISO" \
    -boot d \
    -device virtio-vga-gl \
    -display gtk,gl=on

print_success "Development session completed!"
echo "To test VirGL in Ubuntu:"
echo "1. Boot to live session"
echo "2. Open terminal and run:"
echo "   glxinfo | grep 'OpenGL renderer'"
echo "   glmark2-es2-wayland"
