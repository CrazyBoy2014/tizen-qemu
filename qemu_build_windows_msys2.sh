#!/bin/bash

# QEMU 9.2.4 Build Script for Windows 11 with MSYS2 and VirGL Support
# This script automates the entire process from package installation to VM launch
# Based on Tizen Emulator Enhancement documentation
#
# USAGE:
#   ./qemu_build_windows_msys2.sh [OPTIONS] [EXTRA_CONFIGURE_OPTS]
#
# ARGUMENTS:
#   EXTRA_CONFIGURE_OPTS  Additional configure options for QEMU (e.g., --enable-debug)
#
# OPTIONS:
#   --install-packages    Install required MSYS2 packages
#   --build               Build QEMU from source
#   --run                 Run existing QEMU build (requires ISO_PATH)
#   --full                Full process: install, build, verify (default)
#   --workflow            For GitHub Actions: install, build, verify (skips system update)
#   --help                Show help message
#
# EXAMPLES:
#   # Install required packages only
#   ./qemu_build_windows_msys2.sh --install-packages
#
#   # Build QEMU from source with extra options
#   ./qemu_build_windows_msys2.sh --enable-debug --extra-cflags="-O0" --build
#
#   # Full process (install, build, verify VirGL)
#   ./qemu_build_windows_msys2.sh --full
#
#   # Run existing QEMU build with ISO
#   ./qemu_build_windows_msys2.sh --run /c/Downloads/ubuntu.iso
#
# REQUIREMENTS:
#   - Windows 11
#   - MSYS2 MinGW 64-bit terminal
#   - QEMU 9.2.4 source code
#
# NOTES:
#   - Run this script in MSYS2 MinGW 64-bit terminal as Administrator
#   - Uses WHPX acceleration with kernel-irqchip=off for better performance
#   - Uses VirGL renderer with virtio-vga-gl for OpenGL acceleration
#   - Always uses "build" directory inside the QEMU source directory
#   - Additional configure options can be passed as arguments

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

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

# Check if running in MSYS2 environment
check_msys2() {
    if [[ ! $MSYSTEM ]]; then
        print_error "This script must be run in MSYS2 MinGW terminal"
        print_status "Please run from MSYS2 MinGW 64-bit terminal"
        exit 1
    fi
    print_success "Running in MSYS2 environment: $MSYSTEM"
}

# Global variables
QEMU_SOURCE_PATH=""
ISO_PATH=""
DISK_IMAGE_PATH=""
RUN_MODE=""
CREATE_DISK=""
DISK_SIZE="20G"
BUILD_DIR=""
EXTRA_CONFIGURE_OPTS=()

# Function to validate paths
validate_paths() {
    if [[ ! -d "$QEMU_SOURCE_PATH" ]]; then
        print_error "QEMU source directory not found: $QEMU_SOURCE_PATH"
        exit 1
    fi
    
    if [[ ! -f "$ISO_PATH" ]]; then
        print_error "ISO file not found: $ISO_PATH"
        exit 1
    fi
    
    # Always use "build" directory inside the source directory
    BUILD_DIR="$QEMU_SOURCE_PATH/build"
    
    print_status "Using QEMU source: $QEMU_SOURCE_PATH"
    print_status "Using ISO file: $ISO_PATH"
    print_status "Build directory: $BUILD_DIR"
}

# Function to update system packages
update_system() {
    print_status "=== Updating system packages ==="
    if ! pacman -Syu --noconfirm; then
        print_error "Failed to update system packages"
        exit 1
    fi
    print_success "System packages updated"
}

# Function to install required packages
install_packages() {
    print_status "=== Installing required packages ==="
    local packages=(
        base-devel
        git
        mingw-w64-x86_64-toolchain
        mingw-w64-x86_64-meson
        mingw-w64-x86_64-ninja
        mingw-w64-x86_64-pkgconf
        mingw-w64-x86_64-python
        mingw-w64-x86_64-glib2
        mingw-w64-x86_64-pixman
        mingw-w64-x86_64-zlib
        mingw-w64-x86_64-gtk3
        mingw-w64-x86_64-SDL2
        mingw-w64-x86_64-libslirp
        mingw-w64-x86_64-virglrenderer
        mingw-w64-x86_64-mesa
        mingw-w64-x86_64-ntldd
        mingw-w64-x86_64-python-distlib
        mingw-w64-x86_64-yasm
        mingw-w64-x86_64-libx264
        mingw-w64-x86_64-SDL2_ttf
        mingw-w64-x86_64-SDL2_image
        unzip
    )
    
    if ! pacman -S --needed --noconfirm "${packages[@]}"; then
        print_error "Failed to install required packages"
        exit 1
    fi
    
    print_status "Installing libav libraries..."
    local-libs/scripts/install-libav-windows.sh

    print_success "Required packages installed"
}

# Function to configure QEMU
configure_qemu() {
    print_status "=== Configuring QEMU ==="
    
    # Add `local-libs/prefix/` to pkg-config path for libav support
    # (only required during local build, not DIBS local build)
    local script_dir="$(realpath "$(dirname "${BASH_SOURCE[0]}")")"
    LOCAL_LIBS="${script_dir}/local-libs/prefix"
    export PKG_CONFIG_PATH="${LOCAL_LIBS}/lib/pkgconfig"
    export CFLAGS="-I${LOCAL_LIBS}/include ${CFLAGS-}"
    export LDFLAGS="-L${LOCAL_LIBS}/lib -lx264 ${LDFLAGS-}"
    
    # Remove existing build directory to ensure clean build
    if [[ -d "$BUILD_DIR" ]]; then
        print_status "Removing existing build directory: $BUILD_DIR"
        rm -rf "$BUILD_DIR" || {
            print_error "Failed to remove existing build directory: $BUILD_DIR"
            exit 1
        }
    fi
    
    # Create fresh build directory
    mkdir -p "$BUILD_DIR" || {
        print_error "Failed to create build directory: $BUILD_DIR"
        exit 1
    }
    
    # Change to build directory
    cd "$BUILD_DIR" || {
        print_error "Failed to change to build directory: $BUILD_DIR"
        exit 1
    }
    
    # Display extra configure options if any
    if [ ${#EXTRA_CONFIGURE_OPTS[@]} -gt 0 ]; then
        print_status "Using extra configure options: ${EXTRA_CONFIGURE_OPTS[*]}"
    fi
    
    # Check if bypass.txt exists in source directory
    local bypass_file="$QEMU_SOURCE_PATH/bypass.txt"
    if [[ -f "$bypass_file" ]]; then
        export QEMU_MESON_NATIVE_FILE="$bypass_file"
        print_status "Using meson native file to skip sanity checks: $bypass_file"
    else
        print_status "No bypass.txt found, using default configuration"
    fi
    
    # Combine default and extra configure options
    # Configure with WHPX support and other features, pointing to source directory
    if ! "$QEMU_SOURCE_PATH/configure" \
        --enable-sdl \
        --enable-gtk \
        --enable-slirp \
        --disable-qga-vss \
        --target-list=x86_64-softmmu \
        --enable-whpx \
        --enable-virglrenderer \
        --enable-opengl \
        --enable-virtfs \
        "${EXTRA_CONFIGURE_OPTS[@]}"; then
        print_error "QEMU configuration failed"
        exit 1
    fi
    print_success "QEMU configured successfully in build directory: $BUILD_DIR"
    
    # Unset the environment variable after configuration
    unset QEMU_MESON_NATIVE_FILE
}

# Function to build QEMU
build_qemu() {
    print_status "=== Building QEMU ==="
    
    # Change to build directory
    cd "$BUILD_DIR" || {
        print_error "Failed to change to build directory: $BUILD_DIR"
        exit 1
    }
    
    # Build QEMU in the build directory
    if ! make -j$(nproc); then
        print_error "QEMU build failed"
        exit 1
    fi
    
    print_success "QEMU built successfully in build directory: $BUILD_DIR"
}

# Function to copy libav-related DLLs to build directory
copy_libav_dlls() {
    print_status "=== Copying libav-related DLLs ==="
    
    local LOCAL_LIBS="${QEMU_SOURCE_PATH}/local-libs/prefix"
    
    if [[ -d "$LOCAL_LIBS/lib" ]]; then
        cp "${LOCAL_LIBS}/lib/avcodec-emul-54.dll" "$BUILD_DIR" 2>/dev/null || true
        cp "${LOCAL_LIBS}/lib/avutil-emul-52.dll" "$BUILD_DIR" 2>/dev/null || true
        cp "${LOCAL_LIBS}/lib/avformat-emul-54.dll" "$BUILD_DIR" 2>/dev/null || true
        cp "${LOCAL_LIBS}/lib/avresample-emul-1.dll" "$BUILD_DIR" 2>/dev/null || true
        cp "${LOCAL_LIBS}/lib/libx264-148.dll" "$BUILD_DIR" 2>/dev/null || true
        print_success "libav-related DLLs copied to build directory"
    else
        print_warning "libav libraries directory not found: $LOCAL_LIBS/lib"
    fi
}

# Function to verify VirGL support
verify_virgl() {
    print_status "=== Verifying VirGL support ==="
    
    # Change to build directory
    cd "$BUILD_DIR" || {
        print_error "Failed to change to build directory: $BUILD_DIR"
        exit 1
    }
    
    local cmd="\"$BUILD_DIR/qemu-system-x86_64.exe\" --conf $BUILD_DIR/../device_help.conf"
    print_status "Executing: $cmd"
    
    if eval $cmd | grep -q "virtio-vga-gl"; then
        print_success "VirGL support verified: virtio-vga-gl device found"
    else
        print_error "VirGL support not found. Build may have failed."
        exit 1
    fi
}

# Function to create virtual disk
create_virtual_disk() {
    print_status "=== Creating virtual disk ==="
    
    # Create virtual disk using the qemu-img from build directory
    if ! "$BUILD_DIR/qemu-img.exe" create -f qcow2 "$BUILD_DIR/virtual_disk.qcow2" 20G; then
        print_error "Failed to create virtual disk"
        exit 1
    fi
    print_success "Virtual disk created: $BUILD_DIR/virtual_disk.qcow2"
}

# Function to create custom virtual disk
create_custom_virtual_disk() {
    local disk_path="$1"
    local disk_size="$2"
    
    print_status "=== Creating custom virtual disk ==="
    print_status "Disk path: $disk_path"
    print_status "Disk size: $disk_size"
    
    # Create directory if it doesn't exist
    local disk_dir=$(dirname "$disk_path")
    if [[ ! -d "$disk_dir" ]]; then
        mkdir -p "$disk_dir" || {
            print_error "Failed to create directory: $disk_dir"
            exit 1
        }
    fi
    
    # Create virtual disk with specified size
    if ! "$BUILD_DIR/qemu-img.exe" create -f qcow2 "$disk_path" "$disk_size"; then
        print_error "Failed to create virtual disk"
        exit 1
    fi
    print_success "Virtual disk created: $disk_path"
}

# Function to run QEMU with explicit boot options
run_qemu() {
    print_status "=== Running QEMU ==="

    # Copy libav-related DLLs into build directory
    LOCAL_LIBS="${QEMU_SOURCE_PATH}/local-libs/prefix"
    cp "${LOCAL_LIBS}/lib/avcodec-emul-54.dll" "$BUILD_DIR" || {
        print_error "Failed to copy libav-related DLLs to build directory"
        exit 1
    }
    cp "${LOCAL_LIBS}/lib/avutil-emul-52.dll" "$BUILD_DIR"
    cp "${LOCAL_LIBS}/lib/avformat-emul-54.dll" "$BUILD_DIR"
    cp "${LOCAL_LIBS}/lib/avresample-emul-1.dll" "$BUILD_DIR"
    cp "${LOCAL_LIBS}/lib/libx264-148.dll" "$BUILD_DIR"
    
    # Change to build directory for runtime files
    cd "$BUILD_DIR" || {
        print_error "Failed to change to build directory: $BUILD_DIR"
        exit 1
    }
    
    # Validate run mode
    if [ -n "$RUN_MODE" ] && [[ ! "$RUN_MODE" =~ ^(iso|disk)$ ]]; then
        print_error "Invalid run mode: $RUN_MODE. Use 'iso' or 'disk'."
        exit 1
    fi
    
    # For run mode, disk image is required when using disk mode
    if [[ "$RUN_MODE" = "disk" && -z "$DISK_IMAGE_PATH" ]]; then
        print_error "Disk image path is required for disk mode. Please provide --disk-image PATH."
        show_usage
        exit 1
    fi
    
    # Check if disk image exists when specified
    if [[ -n "$DISK_IMAGE_PATH" && ! -f "$DISK_IMAGE_PATH" && "$CREATE_DISK" != "yes" ]]; then
        print_error "Disk image file not found: $DISK_IMAGE_PATH"
        exit 1
    fi
    
    # Create disk if requested
    if [[ "$CREATE_DISK" == "yes" ]]; then
        if [[ -z "$DISK_IMAGE_PATH" ]]; then
            print_error "Disk image path is required when creating a new disk."
            show_usage
            exit 1
        fi
        create_custom_virtual_disk "$DISK_IMAGE_PATH" "$DISK_SIZE"
    fi

    local cmd="\"$BUILD_DIR/qemu-system-x86_64.exe\" --conf $BUILD_DIR/../device_help.conf"
    print_status "Executing: $cmd"
    
    if eval $cmd | grep -q "virtio-vga-gl"; then
        print_success "VirGL support verified: virtio-vga-gl device found"
    else
        print_error "VirGL support not found. Build may have failed."
        exit 1
    fi
    
    # # Determine boot method
    # if [ "$RUN_MODE" = "iso" ] || [[ -z "$RUN_MODE" && -n "$ISO_PATH" && -z "$DISK_IMAGE_PATH" ]] || [[ -z "$RUN_MODE" && -n "$ISO_PATH" && -n "$DISK_IMAGE_PATH" ]] || [[ "$CREATE_DISK" == "yes" && -n "$ISO_PATH" ]]; then
    #     # Run with ISO (default when ISO is provided)
    #     if [ -z "$ISO_PATH" ]; then
    #         print_error "ISO file required for ISO boot mode. Please provide path to ISO."
    #         exit 1
    #     fi
    #     # If creating disk or disk image is provided, attach it for installation
    #     if [[ -n "$DISK_IMAGE_PATH" ]]; then
    #         print_status "Booting from ISO with disk attachment for installation..."
    #         local cmd="\"$BUILD_DIR/qemu-system-x86_64.exe\" -m 4G -smp 2 -cpu qemu64 -cdrom \"$ISO_PATH\" -drive file=\"$DISK_IMAGE_PATH\",format=qcow2,if=virtio -boot d -device virtio-vga-gl -display sdl,gl=on -accel whpx,kernel-irqchip=off -usb -device usb-tablet -device usb-kbd"
    #     else
    #         print_status "Booting from ISO..."
    #         local cmd="\"$BUILD_DIR/qemu-system-x86_64.exe\" -m 4G -smp 2 -cpu qemu64 -cdrom \"$ISO_PATH\" -device virtio-vga-gl -display sdl,gl=on -accel whpx,kernel-irqchip=off -usb -device usb-tablet -device usb-kbd"
    #     fi
    #     print_status "Executing: $cmd"
    #     eval $cmd
    # elif [ "$RUN_MODE" = "disk" ] || [[ -z "$RUN_MODE" && -z "$ISO_PATH" && -n "$DISK_IMAGE_PATH" ]]; then
    #     # Run from disk
    #     if [ -z "$DISK_IMAGE_PATH" ]; then
    #         print_error "Disk image path is required for disk mode."
    #         exit 1
    #     fi
    #     print_status "Booting from disk..."
    #     local cmd="\"$BUILD_DIR/qemu-system-x86_64.exe\" -m 4G -smp 2 -cpu qemu64 -drive file=\"$DISK_IMAGE_PATH\",format=qcow2,if=virtio -device virtio-vga-gl -display sdl,gl=on -accel whpx,kernel-irqchip=off -usb -device usb-tablet -device usb-kbd"
    #     print_status "Executing: $cmd"
    #     eval $cmd
    # fi
    
    # print_success "VM session completed"
}

# Function to show usage
show_usage() {
    echo "Usage: $0 [OPTIONS] [EXTRA_CONFIGURE_OPTS]"
    echo ""
    echo "EXTRA_CONFIGURE_OPTS: Additional configure options for QEMU"
    echo ""
    echo "Options:"
    echo "  --install-packages           Install required MSYS2 packages"
    echo "  --build                      Build QEMU from source"
    echo "  --run                        Run existing QEMU build (requires ISO_PATH)"
    echo "  --full                       Full process: install, build, verify (default)"
    echo "  --run-mode MODE              In 'run' mode: iso (boot from ISO) or disk (boot from disk)"
    echo "  --disk-image PATH            Path to disk image (required for disk mode)"
    echo "  --create-disk                Create a new disk image for ISO installation"
    echo "  --disk-size SIZE             Size of disk to create (default: 20G)"
    echo "  --help                       Show this help message"
    echo ""
    echo "Examples:"
    echo "  $0 --install-packages"
    echo "  $0 --full"
    echo "  $0 --enable-debug --extra-cflags=\"-O0\" --build"
    echo "  $0 --run /c/Downloads/ubuntu.iso"
    echo "  $0 --run --run-mode disk --disk-image /path/to/disk.qcow2"
    echo ""
    echo "Additional configure options can be passed as arguments:"
    echo "  Example: $0 --enable-debug --extra-cflags=\"-O0\""
}

# Main execution
main() {
    print_status "=== QEMU 9.2.4 Build Script for Windows 11 with MSYS2 ==="
    
    # Check if running in MSYS2
    check_msys2
    
    # Automatically detect QEMU source directory (where script is located)
    local script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
    QEMU_SOURCE_PATH="$script_dir"
    
    # Parse command line arguments
    local mode="--full"
    
    # Process options
    while [[ $# -gt 0 ]]; do
        case $1 in
            --install-packages)
                mode="--install-packages"
                shift
                ;;
            --build)
                mode="--build"
                shift
                ;;
            --run)
                mode="--run"
                shift
                ;;
            --full)
                mode="--full"
                shift
                ;;
            --workflow)
                mode="--workflow"
                shift
                ;;
            --run-mode)
                RUN_MODE="$2"
                shift 2
                ;;
            --disk-image)
                DISK_IMAGE_PATH="$2"
                shift 2
                ;;
            --create-disk)
                CREATE_DISK="yes"
                shift
                ;;
            --disk-size)
                DISK_SIZE="$2"
                shift 2
                ;;
            --help)
                show_usage
                exit 0
                ;;
            -*)
                # Collect extra configure options
                EXTRA_CONFIGURE_OPTS+=("$1")
                shift
                ;;
            *)
                # This should be the ISO path
                if [[ -z "$ISO_PATH" ]]; then
                    ISO_PATH="$1"
                else
                    print_error "Unexpected argument: $1"
                    show_usage
                    exit 1
                fi
                shift
                ;;
        esac
    done
    
    # Validate paths for modes that require them
    case "$mode" in
        --full)
            # Full mode does not require ISO path - just build and verify
            BUILD_DIR="$QEMU_SOURCE_PATH/build"
            print_status "Using QEMU source: $QEMU_SOURCE_PATH"
            print_status "Build directory: $BUILD_DIR"
            ;;
        --workflow)
            # Workflow mode does not require ISO path - just build and verify
            BUILD_DIR="$QEMU_SOURCE_PATH/build"
            print_status "Using QEMU source: $QEMU_SOURCE_PATH"
            print_status "Build directory: $BUILD_DIR"
            ;;
        --build)
            # Build mode does not require ISO path
            BUILD_DIR="$QEMU_SOURCE_PATH/build"
            print_status "Using QEMU source: $QEMU_SOURCE_PATH"
            print_status "Build directory: $BUILD_DIR"
            ;;
        --run)
            # In run mode, either ISO or disk image is required, but not necessarily both
            if [[ -z "$ISO_PATH" && -z "$DISK_IMAGE_PATH" ]]; then
                print_error "Either ISO path or disk image path is required for --run mode"
                show_usage
                exit 1
            fi
            # Validate ISO path if provided
            if [[ -n "$ISO_PATH" && ! -f "$ISO_PATH" ]]; then
                print_error "ISO file not found: $ISO_PATH"
                exit 1
            fi
            # Validate disk image path if provided
            if [[ -n "$DISK_IMAGE_PATH" && ! -f "$DISK_IMAGE_PATH" ]]; then
                print_error "Disk image file not found: $DISK_IMAGE_PATH"
                exit 1
            fi
            # Set build directory for run mode
            BUILD_DIR="$QEMU_SOURCE_PATH/build"
            print_status "Using QEMU source: $QEMU_SOURCE_PATH"
            print_status "Build directory: $BUILD_DIR"
            ;;
    esac
    
    # Execute based on mode
    case "$mode" in
        --install-packages)
            update_system
            install_packages
            ;;
        --build)
            configure_qemu
            build_qemu
            copy_libav_dlls
            ;;
        --run)
            run_qemu
            ;;
        --full)
            update_system
            install_packages
            configure_qemu
            build_qemu
            copy_libav_dlls
            verify_virgl
            ;;
        --workflow)
            # Skip update_system to avoid system restart issues in CI
            install_packages
            configure_qemu
            build_qemu
            copy_libav_dlls
            verify_virgl
            ;;
        *)
            show_usage
            ;;
    esac
    
    print_success "=== Script completed ==="
}

# Run main function with all arguments
main "$@"
