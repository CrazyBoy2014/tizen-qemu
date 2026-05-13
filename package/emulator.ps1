<#
.SYNOPSIS
    Parse Tizen Emulator configuration file and generate QEMU arguments

.DESCRIPTION
    This script parses vm_launch.conf configuration files and generates QEMU command-line arguments.
    Supports two modes of operation.

.PARAMETER ConfigFile
    Path to the configuration file (e.g., vm_launch.conf)

.PARAMETER Action
    Mode of operation:
    - ProcessAndParse: Process the config file to replace QEMU_OPTIONS section, then parse
    - ParseOnly: Parse the config file as-is without modifying QEMU_OPTIONS section

.EXAMPLE
    .\emulator.ps1 -ConfigFile "vm_launch.conf" -Action "ProcessAndParse"
    Processes the config file (replaces QEMU_OPTIONS) and generates QEMU arguments

.EXAMPLE
    .\emulator.ps1 -ConfigFile "vm_launch.conf" -Action "ParseOnly"
    Parses the config file directly without processing QEMU_OPTIONS section
#>
param(
    [Parameter(Mandatory=$true)]
    [string]$ConfigFile,
    
    [Parameter(Mandatory=$true)]
    [ValidateSet("ProcessAndParse", "ParseOnly")]
    [string]$Action
)

# Function to process configuration file before parsing
function Process-ConfigFile {
    param([string]$ConfigFilePath)
    
    if (-not (Test-Path $ConfigFilePath)) {
        Write-Error "ERROR: Configuration file not found: $ConfigFilePath"
        exit 1
    }
    
    # Read the configuration file with proper encoding (MS949 for Windows)
    try {
        $content = Get-Content $ConfigFilePath -Raw -Encoding Default
    } catch {
        Write-Error "ERROR: Failed to read configuration file: $_"
        exit 1
    }
    
    # Check if the file contains [[QEMU_OPTIONS]] section
    if ($content -match '\[\[QEMU_OPTIONS\]\]') {
        # Build new options to replace QEMU_OPTIONS section (same as emulator.sh)
        $newOptions = @(
            "-drive file=`${bios_path}\..\platform\emulator-rootfs.img,format=raw,if=virtio"
            "-drive file=`${bios_path}\..\platform\emulator-sysdata.img,format=raw,if=virtio"
            "-drive file=`${bios_path}\..\platform\emulator-swap.img,format=raw,if=virtio"
            "-accel whpx,kernel-irqchip=off"            
            "-smp `${process_num}"
            "-m `${ram}"
            "-chardev file,path=`${kernel_log},id=con0"
            "-device isa-serial,chardev=con0"
            "-device virtio-serial-pci"
            "-chardev socket,id=vcon,host=localhost,port=2222,server=on,wait=off,telnet=on"
            "-device virtconsole,chardev=vcon"
            "-L `${bios_path}"
            "-kernel `${kernel}"
            "-append console=ttyS0 root=/dev/vda rootwait noapic tsc=unstable host_ip=`${host_ip} sdb_port=26100 console=hvc0"             
            "-display sdl,gl=on"
            "-device virtio-vga-gl"
            "-device virtio-maru-hwkey-pci"
            "-device virtio-maru-touchscreen-pci,max_point=`${max_point}"
            "-M maru-x86-machine"
            "-netdev user,id=net0"
            "-device virtio-net-pci,netdev=net0"
        )
        
        # Process the file: comment out original QEMU_OPTIONS section and add new one
        $lines = $content -split "`r?`n"
        $result = @()
        $inQemuOptions = $false
        $newOptionsAdded = $false
        
        foreach ($line in $lines) {
            if ($line -match '^\[\[QEMU_OPTIONS\]\]') {
                $inQemuOptions = $true
                $result += "# " + $line
                $result += "[[QEMU_OPTIONS_REPLACED]]"
                foreach ($opt in $newOptions) {
                    $result += $opt
                }
                $newOptionsAdded = $true
            } elseif ($line -match '^\[\[' -and $inQemuOptions) {
                # New section started
                $inQemuOptions = $false
                $result += $line
            } elseif ($inQemuOptions) {
                # Comment out lines in QEMU_OPTIONS section
                $result += "# " + $line
            } else {
                # Keep all other lines as they are
                $result += $line
            }
        }
        
        $newContent = $result -join "`r`n"
        
        # Write to temp file
        $tempFile = [System.IO.Path]::GetTempFileName()
        Set-Content -Path $tempFile -Value $newContent -NoNewline -Encoding UTF8
        
        return $tempFile
    }
    
    return $ConfigFilePath
}

# Function to parse configuration file
function Parse-ConfigFile {
    param([string]$ConfigFilePath)
    
    if (-not (Test-Path $ConfigFilePath)) {
        Write-Error "ERROR: Configuration file not found: $ConfigFilePath"
        exit 1
    }
    
    # Read with proper encoding
    try {
        $lines = Get-Content $ConfigFilePath -Encoding Default
    } catch {
        Write-Error "ERROR: Failed to read configuration file: $_"
        exit 1
    }
    $currentSection = ""
    $variables = @{}
    $qemuOptions = @()
    
    foreach ($line in $lines) {
        $trimmedLine = $line.Trim()
        
        # Skip empty lines and comments
        if ([string]::IsNullOrWhiteSpace($trimmedLine) -or $trimmedLine.StartsWith('#')) {
            continue
        }
        
        # Check for section headers (including commented ones)
        if ($trimmedLine -match '#?\[\[(.+)\]\]') {
            $sectionLine = $trimmedLine -replace '^#\s*', ''
            $currentSection = $sectionLine -match '\[\[(.+)\]\]' | Out-Null
            $currentSection = $matches[1]
            continue
        }
        
        # Parse VARIABLES section
        if ($currentSection -eq "VARIABLES") {
            if ($trimmedLine -match '^([^=]+)=(.+)$') {
                $varName = $matches[1].Trim()
                $varValue = $matches[2].Trim()
                
                # Skip if variable name is empty or starts with a dash
                if ($varName -and -not $varName.StartsWith('-')) {
                    # Remove surrounding quotes if they exist
                    if ($varValue -match '^"(.+)"$') {
                        $varValue = $matches[1]
                    } elseif ($varValue -match "^'(.+)'$") {
                        $varValue = $matches[1]
                    }
                    
                    $variables[$varName] = $varValue
                }
            }
            continue
        }
        
        # Parse QEMU_OPTIONS section (including replaced options)
        if ($currentSection -eq "QEMU_OPTIONS" -or $currentSection -eq "QEMU_OPTIONS_REPLACED") {
            $qemuOptions += $trimmedLine
        }
    }
    
    # Debug: show parsed variables (commented out for production)
    # Write-Host "DEBUG: Parsed $($variables.Count) variables" -ForegroundColor Yellow
    # foreach ($var in $variables.GetEnumerator()) {
    #     Write-Host "DEBUG: $($var.Name) = $($var.Value)" -ForegroundColor Cyan
    # }
    
    if ($qemuOptions.Count -eq 0) {
        Write-Error "ERROR: No QEMU options found in configuration file"
        exit 1
    }
    
    # Combine all QEMU options
    $qemuArgs = $qemuOptions -join " "
    
    # Perform recursive variable substitution
    # Write-Host "DEBUG: Starting variable substitution..." -ForegroundColor Yellow
    # Write-Host "DEBUG: Original QEMU args: $qemuArgs" -ForegroundColor Magenta
    
    $substitutedOptions = $qemuArgs
    $prevOptions = ""
    $maxIterations = 10
    $iteration = 0
    
    while ($substitutedOptions -ne $prevOptions -and $iteration -lt $maxIterations) {
        $prevOptions = $substitutedOptions
        $iteration++
        
        # Find all ${var} patterns using simple regex
        $pattern = '\$\{([a-zA-Z_][a-zA-Z0-9_]*)\}'
        $matches = [regex]::Matches($prevOptions, $pattern)
        
        # Write-Host "DEBUG: Iteration $iteration, found $($matches.Count) variables to substitute" -ForegroundColor Green
        
        foreach ($match in $matches) {
            $varName = $match.Groups[1].Value
            $varValue = ""
            
            if ($variables.ContainsKey($varName)) {
                $varValue = $variables[$varName]
                # Write-Host "DEBUG: Replacing ${$varName} with '$varValue'" -ForegroundColor Gray
            }
            
            # Use simple string replace instead of regex replace
            $substitutedOptions = $substitutedOptions -replace [regex]::Escape('${' + $varName + '}'), $varValue
        }
        
        # Write-Host "DEBUG: After iteration ${iteration}: $($substitutedOptions.Substring(0, [Math]::Min(100, $substitutedOptions.Length)))..." -ForegroundColor DarkGray
    }
    
    # Write-Host "DEBUG: Final substituted args: $($substitutedOptions.Substring(0, [Math]::Min(150, $substitutedOptions.Length)))..." -ForegroundColor Yellow
    
    # Post-process to handle -append option properly (wrap value in quotes if it contains spaces)
    $tokens = $substitutedOptions -split '\s+'
    $result = @()
    $i = 0
    
    while ($i -lt $tokens.Count) {
        if ($tokens[$i] -eq "-append" -and $i + 1 -lt $tokens.Count) {
            # Found -append, collect all fields until next option (starts with -)
            $appendValue = ""
            $i++
            while ($i -lt $tokens.Count -and -not $tokens[$i].StartsWith('-')) {
                if ($appendValue -eq "") {
                    $appendValue = $tokens[$i]
                } else {
                    $appendValue = "$appendValue $($tokens[$i])"
                }
                $i++
            }
            
            # Clean up all quotes in append value
            # Remove all double quotes completely since we'll re-quote the entire value
            $appendValue = $appendValue -replace '"', ''
            # Trim leading/trailing whitespace
            $appendValue = $appendValue.Trim()
            
            # Add the quoted append value
            $result += "-append"
            $result += "`"$appendValue`""
        } else {
            # Regular field
            $result += $tokens[$i]
            $i++
        }
    }
    
    return $result -join " "
}

# Main execution
if ($Action -eq "ProcessAndParse") {
    # Process configuration file (replace QEMU_OPTIONS section)
    $processedFile = Process-ConfigFile -ConfigFilePath $ConfigFile
    
    # Parse configuration file and get QEMU options
    $qemuArgs = Parse-ConfigFile -ConfigFilePath $processedFile
    
    # Clean up temporary file if it's different from the original
    if ($processedFile -ne $ConfigFile -and (Test-Path $processedFile)) {
        Remove-Item $processedFile -Force
    }
    
    # Output the result
    Write-Output $qemuArgs
} elseif ($Action -eq "ParseOnly") {
    # Parse configuration file directly without processing
    # This mode uses the original QEMU_OPTIONS section as-is
    $qemuArgs = Parse-ConfigFile -ConfigFilePath $ConfigFile
    
    # Output the result
    Write-Output $qemuArgs
}
