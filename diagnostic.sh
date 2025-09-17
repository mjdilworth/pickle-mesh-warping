#!/bin/bash
# diagnostic.sh - Collects system and video diagnostics for Pickle Mesh Warping

# Output file
OUTFILE="pickle-diagnostics-$(date +%Y%m%d-%H%M%S).txt"

echo "Collecting diagnostics to $OUTFILE..."

# Function to run command and append to output file
run_cmd() {
    echo "=== $1 ===" >> "$OUTFILE"
    echo "Command: $2" >> "$OUTFILE"
    echo "" >> "$OUTFILE"
    eval "$2" >> "$OUTFILE" 2>&1
    echo "" >> "$OUTFILE"
    echo "" >> "$OUTFILE"
}

# System information
run_cmd "System Information" "uname -a"
run_cmd "CPU Information" "cat /proc/cpuinfo | grep 'model name' | head -1"
run_cmd "Memory Information" "free -h"
run_cmd "Disk Space" "df -h"

# Video related information
run_cmd "OpenGL/GLES Information" "glxinfo 2>/dev/null || echo 'glxinfo not available'"
run_cmd "DRM Information" "modetest -l"
run_cmd "ffmpeg Decoders" "ffmpeg -decoders | grep h264"
run_cmd "Hardware Acceleration" "vainfo 2>/dev/null || echo 'vainfo not available'"

# Package information
run_cmd "Required Packages" "dpkg -l | grep -E 'ffmpeg|libav|mesa|drm'"

# Check Raspberry Pi specific info if applicable
if [ -f /proc/device-tree/model ] && grep -q "Raspberry Pi" /proc/device-tree/model; then
    run_cmd "Raspberry Pi Model" "cat /proc/device-tree/model"
    
    if [ -f /boot/config.txt ]; then
        run_cmd "RPi Config" "cat /boot/config.txt | grep -v '^#'"
    fi
    
    if command -v vcgencmd &> /dev/null; then
        run_cmd "GPU Memory" "vcgencmd get_mem gpu"
        run_cmd "CPU Temperature" "vcgencmd measure_temp"
        run_cmd "Clock Speeds" "vcgencmd measure_clock arm; vcgencmd measure_clock core"
        run_cmd "Codecs" "vcgencmd codec_enabled H264"
    fi
fi

echo "Diagnostics collection complete. Please attach $OUTFILE when reporting issues."
echo "You can view the diagnostics with: less $OUTFILE"