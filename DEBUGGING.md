# Debugging Guide for Pickle Mesh Warping

This guide provides information on how to troubleshoot and debug common issues with the Pickle Mesh Warping application, particularly related to video playback.

## Video Decoding Issues

### Common Debug Messages

When running the application, look for the following debug messages in the console output:

```
[DEBUG] Got NV12 frame      # Indicates successful frame decoding and conversion
[DEBUG] Drawing frame       # Indicates the frame is being rendered
[DEBUG] Drawing with YUV program  # Indicates the shader program is active
```

### Understanding Error Messages

1. **EAGAIN errors (-11)**:
   - Message: `[DEBUG] Receive frame returned -11 (EAGAIN)`
   - Cause: The decoder needs more input data before it can produce a frame
   - Solution: This is handled automatically by the application. If you see many of these without eventual frame output, the video format may be incompatible.

2. **Frame conversion errors**:
   - Message: `[ERROR] Could not allocate frame data`
   - Cause: Usually indicates insufficient memory or incompatible format
   - Solution: Verify the video format is supported (H.264 recommended)

3. **Hardware acceleration errors**:
   - Message: `Failed to initialize V4L2 decoder`
   - Cause: Hardware decoder not available or not functioning correctly
   - Solution: The application will automatically fall back to software decoding

## Performance Troubleshooting

If experiencing poor performance:

1. Check CPU usage with `top` while the application is running
2. Verify GPU rendering is active by looking for the `[DEBUG] Drawing with YUV program` message
3. For Raspberry Pi: Ensure you have allocated sufficient GPU memory in `raspi-config`

## Common Solutions

1. **Blank or corrupted display**:
   - Try a different video file to rule out file corruption
   - Verify the video format is H.264 (`ffprobe /path/to/video.mp4`)
   - Run with `sudo` to ensure proper DRM/KMS access

2. **Application crashes**:
   - Check system logs: `dmesg | tail`
   - Look for memory errors: `journalctl -xe`

3. **Slow performance**:
   - Reduce video resolution 
   - Check for overheating (particularly on Raspberry Pi)
   - Close other GPU-intensive applications

## Debug Build

To build with additional debugging information:

```bash
make clean
CFLAGS="-DDEBUG_VIDEO -g" make
```

This will enable additional debug output in the console.