# Pickle Mesh Warping

## Overview
The Pickle Mesh Warping project is a video player application that implements advanced mesh warping and perspective correction techniques. It is designed to run on platforms like the Raspberry Pi, utilizing hardware acceleration for smooth video playback.

### Recent Improvements
- Fixed issues with video decoding on Raspberry Pi by replacing the hardware H.264 decoder (h264_v4l2m2m) with a more reliable software decoder
- Added comprehensive error handling for decoder EAGAIN errors
- Implemented proper YUV420P to NV12 format conversion for GPU texture rendering
- Enhanced keyboard controls for quitting and perspective adjustment

## Features
- **Mesh Warping**: Create and manipulate mesh grids for video distortion and correction.
- **Perspective Pinning**: Adjust the viewing perspective by pinning specific corners of the video frame.
- **Shader Support**: Custom shaders for rendering mesh warping and perspective transformations.
- **Joystick and Keyboard Input**: Support for user input to control video playback and adjustments.

## Directory Structure
- `src/core`: Contains the main implementation of the video player.
- `src/mesh`: Implements mesh warping and interpolation methods.
- `src/keystone`: Implements keystone correction and perspective transformation logic.
- `src/shaders`: Contains GLSL shader files for rendering.
- `src/config`: Handles configuration loading from JSON files.
- `src/input`: Implements input handling for joystick and keyboard.
- `tests`: Contains unit tests for various functionalities.
- `examples`: Provides sample configuration files for different use cases.

## Build Instructions
To build the project, navigate to the project root directory and run:
```
make
```

For a debug build with additional logging:
```
make debug
```

## Usage
Run the application with the following command:
```
sudo ./pickle /path/to/video.mp4
```

### Video Playback Controls
- **ESC or Q key**: Quit the application
- **Keys 1-4**: Select which corner to adjust for keystone correction
- **Arrow keys**: Move the selected corner
- **Ctrl+C**: Sends SIGINT, which triggers a clean shutdown

### Troubleshooting Video Playback
If you experience issues with video playback:

1. The application now uses a software H.264 decoder by default, which has better compatibility across different hardware platforms than hardware decoders.

2. If you encounter blank screens or decoding issues, check the console output for debug messages. Common issues:
   - EAGAIN errors from the decoder (indicates need for more input packets)
   - Format conversion errors (indicates incompatible video format)
   - Missing hardware acceleration support

3. A working backup version is saved as `pickle-working` for reference.

## Debugging Tools
For troubleshooting more complex issues:

1. **Diagnostics Script**: Run `./diagnostic.sh` to collect system information, which can be helpful for reporting issues.
2. **Debug Build**: Build with `make debug` to enable additional logging.
3. **Debugging Guide**: See `DEBUGGING.md` for detailed troubleshooting steps and common solutions.

## Configuration
Configuration files can be found in the `examples/sample_configs` directory. You can modify these files to customize the mesh warping and perspective settings.

## Contributing
Contributions are welcome! Please submit a pull request or open an issue for any enhancements or bug fixes.

## License
This project is licensed under the MIT License. See the LICENSE file for more details.