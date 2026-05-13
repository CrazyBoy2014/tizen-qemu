#!/bin/bash

# QEMU 9.2.4 VirGL/VirtioGPU Build Script
# Usage: ./qemu_build_linux.sh [OPTIONS]

QEMU_SOURCE_PATH="$(realpath "$(dirname "${BASH_SOURCE[0]}")")"

# Default configure options
DEFAULT_CONFIGURE_OPTS=(
    "--enable-virglrenderer"
    "--enable-opengl"
    "--enable-gtk"
    "--enable-sdl"
    "--enable-kvm"
    "--target-list=x86_64-softmmu"
    "--audio-drv-list=pa,alsa"
    "--enable-slirp"
    "--enable-virtfs"
)

# Execution modes
MODE="full"  # default mode
UBUNTU_ISO=""

set -e  # Exit on any error

# Function to display help
show_help() {
    echo "Usage: $0 [OPTIONS] [--mode MODE]"
    echo ""
    echo "Options:"
    echo "  --mode MODE     Execution mode: full (default), build"
    echo "  --help          Display this help message"
    echo ""
    echo "In 'full' mode, the script will:"
    echo "  1. Install dependencies"
    echo "  2. Configure QEMU with default and additional options"
    echo "  3. Build QEMU"
    echo "  4. Verify VirGL support"
    echo ""
    echo "In 'build' mode, the script will:"
    echo "  1. Build QEMU (make only, no configure)"
    echo ""
    echo "Additional configure options can be passed as arguments:"
    echo "  Example: $0 --enable-debug --extra-cflags=\"-O0\""
}

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Function to print colored output
print_status() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}


print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Parse command line arguments
EXTRA_CONFIGURE_OPTS=()

while [[ $# -gt 0 ]]; do
    case $1 in
        --mode)
            MODE="$2"
            shift 2
            ;;
        --help)
            show_help
            exit 0
            ;;
        *)
            # Assume any argument is a configure option
            EXTRA_CONFIGURE_OPTS+=("$1")
            shift
            ;;
    esac
done

# Validate mode
if [[ ! "$MODE" =~ ^(full|build)$ ]]; then
    print_error "Invalid mode: $MODE. Use 'full' or 'build'."
    exit 1
fi

BUILD_DIR="build"

print_status "Starting QEMU 9.2.4 VirGL/VirtioGPU build process..."
print_status "Mode: $MODE"

# Handle different execution modes
case $MODE in
    build)
        # Just build (make only)
        print_status "Building QEMU (make only)..."
        if [ ! -d "$BUILD_DIR" ]; then
            print_error "Build directory not found. Please run full build first."
            exit 1
        fi
        cd "$BUILD_DIR"
        
        print_status "Compiling QEMU (this may take a while)..."
        make -j$(nproc)
        
        print_success "QEMU built successfully"
        
        # Verify VirGL support
        print_status "Verifying VirGL support..."
        if ./qemu-system-x86_64 -device help | grep -q "virtio-vga-gl"; then
            print_success "VirGL support verified: virtio-vga-gl device found"
        else
            print_error "VirGL support not found. Build may have failed."
            exit 1
        fi
        exit 0
        ;;
esac

# Step 1: Install Dependencies
print_status "Step 1: Installing dependencies..."
if command -v apt &> /dev/null; then
    print_status "Updating package list..."
    sudo apt update
    
    print_status "Installing build tools..."
    sudo apt install -y build-essential ninja-build pkg-config python3-venv
    sudo apt install -y python3-tomli flex bison
    
    print_status "Installing core libraries..."
    sudo apt install -y libglib2.0-dev libpixman-1-dev zlib1g-dev
    
    print_status "Installing graphics libraries for VirGL..."
    sudo apt install -y libvirglrenderer-dev libepoxy-dev libdrm-dev
    sudo apt install -y libgbm-dev libegl1-mesa-dev libgl1-mesa-dev
    sudo apt install -y libgles2-mesa-dev libglvnd-dev
    
    print_status "Installing display backends..."
    sudo apt install -y libsdl2-dev libgtk-3-dev
    sudo apt install -y libsdl2-ttf-dev
    sudo apt install -y libsdl2-image-dev
    
    print_status "Installing audio and virtualization support..."
    sudo apt install -y libpulse-dev libasound2-dev qemu-kvm

    print_status "Installing network libraries..."
    sudo apt install -y libslirp-dev
    
    print_status "Installing video libraries..."
    sudo apt install -y libv4l-dev libva-dev
    # install libav in `local-libs/prefix/`
    sudo apt install -y yasm libx264-dev

    print_status "Installing libav libraries..."
    local-libs/scripts/install-libav-ubuntu.sh

    print_success "Dependencies installed successfully"
else
    print_error "apt package manager not found. Please install dependencies manually."
    exit 1
fi

# Step 2: Build QEMU
print_status "Step 2: Building QEMU 9.2.4..."

# Check if we're in the QEMU source directory
if [ ! -f "configure" ]; then
    print_error "configure script not found. Please run this script from the QEMU source directory."
    exit 1
fi

# Add `local-libs/prefix/` to pkg-config path for libav support
# (only required during local build, not DIBS local build)
LOCAL_LIBS="${QEMU_SOURCE_PATH}/local-libs/prefix"
export PKG_CONFIG_PATH="${LOCAL_LIBS}/lib/pkgconfig"
export CFLAGS="-I${LOCAL_LIBS}/include ${CFLAGS-}"
# Add explicit linking for x264 library that libavcodec depends on
export LDFLAGS="-L${LOCAL_LIBS}/lib -lx264 ${LDFLAGS-}"

# Create and enter build directory
if [ -d "$BUILD_DIR" ]; then
    print_warning "Build directory exists, cleaning it..."
    rm -rf "$BUILD_DIR"
fi

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

print_status "Configuring QEMU with VirGL support..."
# Combine default and extra configure options
ALL_CONFIGURE_OPTS=("${DEFAULT_CONFIGURE_OPTS[@]}" "${EXTRA_CONFIGURE_OPTS[@]}")

# Display configure options
print_status "Using configure options: ${ALL_CONFIGURE_OPTS[*]}"

../configure "${ALL_CONFIGURE_OPTS[@]}"

print_status "Compiling QEMU (this may take a while)..."
make -j$(nproc)

print_success "QEMU 9.2.4 built successfully"

# Step 3: Verify VirGL Support
print_status "Step 3: Verifying VirGL support..."
if LD_LIBRARY_PATH="${LOCAL_LIBS}/lib" ./qemu-system-x86_64 --conf ../device_help.conf | grep -q "virtio-vga-gl"; then
    print_success "VirGL support verified: virtio-vga-gl device found"
else
    print_error "VirGL support not found. Build may have failed."
    exit 1
fi

print_success "QEMU build completed successfully!"
