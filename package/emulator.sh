#!/bin/sh

if [ "$(uname | cut -c 1-5)" = "Linux" ]; then
# under linux
SCRIPT_DIR=$(dirname "$(readlink -f "$0")")
EMULATOR_INSTALLED_PATH=$(readlink -f "$SCRIPT_DIR/..")
EMULATOR_BIN_PATH=$EMULATOR_INSTALLED_PATH/bin

# set env variables for linux
# LD_LIBRARY_PATH is not mandatory anymore, but we leave it for sure.
export LD_LIBRARY_PATH="$EMULATOR_BIN_PATH":

elif [ "$(uname | cut -c 1-6)" = "Darwin" ]; then
# under darwin
EMULATOR_INSTALLED_PATH=$(cd "$(dirname "$0")"; cd ..; pwd)
EMULATOR_BIN_PATH=$EMULATOR_INSTALLED_PATH/bin

# set env variables for darwin
# nothing now...

elif [ "$(uname | cut -c 1-5)" = "MINGW" ]; then
# under mingw
SCRIPT_DIR=$(dirname "$(readlink -f "$0")")
EMULATOR_INSTALLED_PATH=$(readlink -f "$SCRIPT_DIR/..")
EMULATOR_BIN_PATH=$EMULATOR_INSTALLED_PATH/bin
# set env variables for windows
# for SDL display
export SDL_STDIO_REDIRECT=0

fi

# set platform independent environment variables
# for VIGS
export VIGS_SYNC_READ_PIXELS=1

# Function to process configuration file before parsing
process_config_file() {
    config_file="$1"
    temp_file=$(mktemp)
    
    if [ ! -f "$config_file" ]; then
        echo "ERROR: Configuration file not found: $config_file" >&2
        exit 1
    fi
    
    # Copy the original file to a temporary file
    cp "$config_file" "$temp_file"
    
    # Check if the file contains [[QEMU_OPTIONS]] section
    if grep -q '^\[\[QEMU_OPTIONS\]\]' "$temp_file"; then
        # Comment out the [[QEMU_OPTIONS]] section and replace with new options
        awk '
        BEGIN {
            in_qemu_options = 0
            new_options_added = 0
        }
        /^\[\[QEMU_OPTIONS\]\]/ {
            in_qemu_options = 1
            # Comment out the section header
            print "# " $0
            # Add a new section header for the replacement options
            print "[[QEMU_OPTIONS_REPLACED]]"
            # Add the new options
            #print "-drive ${drive},id=drive"
            #print "-drive ${swap},id=swap"
            # Temporary set the prebuilt image for testing.
            print "-drive file=${bios_path}/../platform/emulator-rootfs.img,format=raw,if=virtio"
            print "-drive file=${bios_path}/../platform/emulator-sysdata.img,format=raw,if=virtio"
            print "-drive file=${bios_path}/../platform/emulator-swap.img,format=raw,if=virtio"
            print "-enable-kvm"
            print "-cpu host"
            print "-smp ${process_num}"
            print "-m ${ram}"
            print "-chardev file,path=${kernel_log},id=con0"
            #print "-chardev stdio,id=con0,signal=off,logfile=${kernel_log}"
            print "-device isa-serial,chardev=con0"
            print "-device virtio-serial-pci"
            ### virtual console for telnet client
            print "-chardev socket,id=vcon,host=localhost,port=2222,server=on,wait=off,telnet=on"
            print "-device virtconsole,chardev=vcon"
            print "-L ${bios_path}"
            print "-kernel ${kernel}"
            print "-append console=ttyS0 root=/dev/vda rootwait noapic tsc=unstable host_ip=${host_ip} sdb_port=26100 console=hvc0"
            print "-display sdl,gl=on"
            print "-device virtio-vga-gl"
            # print "-nic user,hostfwd=::26101-:26101,ipv6=off"
            print "-device virtio-maru-hwkey-pci"
            print "-device virtio-maru-touchscreen-pci,max_point=${max_point}"
            print "-M maru-x86-machine"
            print "-netdev user,id=net0"
	        print "-device virtio-net-pci,netdev=net0"  
            new_options_added = 1
            next
        }
        /^\[\[.*\]\]/ {
            # Another section started, so we'"'"'re no longer in QEMU_OPTIONS
            if (in_qemu_options) {
                in_qemu_options = 0
            }
            print $0
            next
        }
        in_qemu_options {
            # Comment out lines in QEMU_OPTIONS section
            print "# " $0
            next
        }
        {
            # Print all other lines as they are
            print $0
        }
        END {
            # If we never found the QEMU_OPTIONS section, add it at the end
            if (!new_options_added) {
                print ""
                print "[[QEMU_OPTIONS]]"
                #print "-drive file=${drive},id=drive"
                #print "-drive file=${swap},id=swap"
                print "-drive file=${bios_path}/../platform/emulator-rootfs.img,format=raw,if=virtio"
                print "-drive file=${bios_path}/../platform/emulator-sysdata.img,format=raw,if=virtio"
                print "-drive file=${bios_path}/../platform/emulator-swap.img,format=raw,if=virtio"
                print "-enable-kvm"
                print "-smp ${process_num}"
                print "-m ${ram}"
                print "-chardev file,path=${kernel_log},id=con0"
                print "-device isa-serial,chardev=con0"
                print "-device virtio-serial-pci"
                ### virtual console for telnet client
                print "-chardev socket,id=vcon,host=localhost,port=2222,server=on,wait=off,telnet=on"
                print "-device virtconsole,chardev=vcon"
                print "-L ${bios_path}"
                print "-kernel ${kernel}"
                print "-append console=ttyS0 root=/dev/vda rootwait noapic tsc=unstable host_ip=${host_ip} sdb_port=26100 console=hvc0"
                print "-display sdl,gl=on"
                print "-device virtio-vga-gl"
                # print "-nic user,hostfwd=::26101-:26101,ipv6=off"
                print "-device virtio-maru-hwkey-pci"
                print "-device virtio-maru-touchscreen-pci,max_point=${max_point}"
                print "-M maru-x86-machine"
                print "-netdev user,id=net0"
                print "-device virtio-net-pci,netdev=net0"                
            }
        }
        ' "$temp_file" > "${temp_file}.new"
        mv "${temp_file}.new" "$temp_file"
    fi
    
    echo "$temp_file"
}

# Function to parse configuration file
parse_config_file() {
    local config_file="$1"
    
    if [ ! -f "$config_file" ]; then
        echo "ERROR: Configuration file not found: $config_file" >&2
        exit 1
    fi
    
    # echo "Parsing configuration file: $config_file"  # Commented out to avoid mixing with QEMU args
    
    local current_section=""
    local qemu_options=""
    
    # Declare associative array for variables (bash 4+)
    # For POSIX compliance, we'll use a different approach
    
    # Read configuration file line by line
    while IFS= read -r line || [ -n "$line" ]; do
        # Skip empty lines and comments
        case "$line" in
            \#*|'') continue ;;
        esac
        
        # Check for section headers (including commented ones from processing)
        if echo "$line" | grep -q '^\[\[' || echo "$line" | grep -q '^# \[\['; then
            # Extract section name (remove # prefix if commented)
            section_line=$(echo "$line" | sed 's/^# //')
            current_section=$(echo "$section_line" | sed 's/\[\[\(.*\)\]\]/\1/')
            continue
        fi
        
        # Parse VARIABLES section
        if [ "$current_section" = "VARIABLES" ]; then
            # Extract variable name and value
            var_name=$(echo "$line" | cut -d'=' -f1)
            var_value=$(echo "$line" | cut -d'=' -f2-)
            
            # Remove leading/trailing whitespace from variable name
            var_name=$(echo "$var_name" | sed 's/^[[:space:]]*//;s/[[:space:]]*$//')
            
            # Skip if variable name is empty or starts with a dash
            if [ -n "$var_name" ] && [ "${var_name#-}" = "$var_name" ]; then
                # Export variable for later substitution
                export "$var_name=$var_value"
            fi
        fi
        
        # Parse QEMU_OPTIONS section (including replaced options)
        if [ "$current_section" = "QEMU_OPTIONS" ] || [ "$current_section" = "QEMU_OPTIONS_REPLACED" ]; then
            # Add line to qemu_options
            if [ -n "$qemu_options" ]; then
                qemu_options="${qemu_options} ${line}"
            else
                qemu_options="${line}"
            fi
        fi
    done < "$config_file"
    
    if [ -z "$qemu_options" ]; then
        echo "ERROR: No QEMU options found in configuration file" >&2
        exit 1
    fi
    
    # Perform recursive variable substitution in QEMU options
    local substituted_options="$qemu_options"
    local prev_options=""
    local max_iterations=10  # Prevent infinite loops
    local iteration=0
    
    # Continue substituting until no more variables are found or max iterations reached
    while [ "$substituted_options" != "$prev_options" ] && [ $iteration -lt $max_iterations ]; do
        prev_options="$substituted_options"
        iteration=$((iteration + 1))
        
            # Replace each ${var} with its actual value
            # Use a more robust approach that handles nested variables
            for var_name in $(echo "$prev_options" | grep -o '\${[a-zA-Z_][a-zA-Z0-9_]*}' | sed 's/\${//;s/}//' | sort -u); do
                # Get the value of the variable
                eval "var_value=\$${var_name}"
                
                # If variable is not set, use empty string
                if [ -z "$var_value" ]; then
                    var_value=""
                fi
                
                # Handle quotes properly
                # If the variable value already contains quotes, we need to be careful
                # Remove surrounding quotes from var_value if they exist
                if [ "${var_value#\"}" != "$var_value" ] && [ "${var_value%\"}" != "$var_value" ]; then
                    # Variable value is quoted, remove the quotes
                    var_value_unquoted="${var_value#\"}"
                    var_value_unquoted="${var_value_unquoted%\"}"
                else
                    var_value_unquoted="$var_value"
                fi
                
                # Escape special characters for sed
                escaped_var_value=$(echo "$var_value_unquoted" | sed 's/[&/\]/\\&/g')
                substituted_options=$(echo "$substituted_options" | sed "s|\${${var_name}}|${escaped_var_value}|g")
            done
    done
    
    # Post-process to ensure -append option value is properly quoted
    # This handles cases where the append value contains spaces
    # We need to find -append followed by a value with spaces and wrap the value in quotes
    temp_options="$substituted_options"
    
    # Special handling for -append to ensure proper quoting
    # We need to find -append and quote everything that follows until the next option
    temp_options=$(echo "$temp_options" | awk '{
        result = ""
        i = 1
        while (i <= NF) {
            if ($i == "-append" && i + 1 <= NF) {
                # Found -append, collect all fields until next option (starts with -)
                append_value = ""
                i++
                while (i <= NF && substr($i, 1, 1) != "-") {
                    if (append_value == "") {
                        append_value = $i
                    } else {
                        append_value = append_value " " $i
                    }
                    i++
                }
                # Add the quoted append value
                if (result == "") {
                    result = "-append \"" append_value "\""
                } else {
                    result = result " -append \"" append_value "\""
                }
            } else {
                # Regular field
                if (result == "") {
                    result = $i
                } else {
                    result = result " " $i
                }
                i++
            }
        }
        print result
    }')
    
    # Output the substituted options
    echo "$temp_options"
}

# check "--with-gdb"
WITH_GDB="no"
if [ "$1" = "--with-gdb" ]; then
	shift
	WITH_GDB="yes"
fi

# # check "--conf" option
# if [ "$1" = "--conf" ]; then
# 	if [ -z "$2" ]; then
# 		echo "ERROR: --conf option requires a configuration file argument" >&2
# 		exit 1
# 	fi
	
# 	CONFIG_FILE="$2"
# 	shift 2
	
# 	# Process configuration file to replace QEMU_OPTIONS section
# 	#PROCESSED_CONFIG_FILE=$(process_config_file "$CONFIG_FILE")
	
# 	# Parse configuration file and get QEMU options
# 	QEMU_ARGS=$(parse_config_file "$CONFIG_FILE")
	
# 	# Clean up temporary file
# 	#rm -f "$PROCESSED_CONFIG_FILE"
	
# 	# Set positional parameters to parsed QEMU arguments
# 	# We'll use a simple approach that should work for most cases
	
# 	# Save the current IFS
# 	OLD_IFS="$IFS"
	
# 	# Set IFS to split on spaces
# 	IFS=' '
	
# 	# Set the positional parameters
# 	# This will split QEMU_ARGS on spaces
# 	set -- $QEMU_ARGS
	
# 	# Restore the original IFS
# 	IFS="$OLD_IFS"
# fi

# try to use default conf file if no options provided
if [ -z $1 ]; then
	if [ -e $HOME/.emulator_default.conf ]; then
		set -- "--conf" "$HOME/.emulator_default.conf"
		echo "No options provided. Use default conf file [$HOME/.emulator_default.conf]."
	fi
fi

# run emulator
if [ "$WITH_GDB" = "yes" ]; then
	echo "Would run with gdb: $EMULATOR_BIN_PATH/emulator-x86_64 $@"
    # gdb --args "$EMULATOR_BIN_PATH/emulator-x86_64" "$@"
else
	echo "Would run: $EMULATOR_BIN_PATH/emulator-x86_64 $@"
	# Comment out the line below to just print what would be executed
	eval "\"$EMULATOR_BIN_PATH/emulator-x86_64\" $@"
fi
