# Vertex shader for mesh warping with perspective pinning

#version 330 core

layout(location = 0) in vec2 a_position; // Input vertex position
layout(location = 1) in vec2 a_texCoord; // Input texture coordinates

uniform mat4 u_projection; // Projection matrix
uniform mat4 u_model;      // Model matrix
uniform mat4 u_view;       // View matrix

// Array of control points for mesh warping
uniform vec2 u_meshPoints[16]; // Assuming a 4x4 mesh grid

// Output to fragment shader
out vec2 v_texCoord; // Pass texture coordinates to fragment shader
out vec2 v_warpedPosition; // Pass warped position to fragment shader

void main() {
    // Calculate the warped position based on the mesh points
    vec2 warpedPosition = a_position;

    // Implementing bilinear interpolation for mesh warping
    // Assuming a 4x4 grid, calculate the indices of the surrounding control points
    int xIndex = int(warpedPosition.x * 3.0); // Scale to 0-3 range
    int yIndex = int(warpedPosition.y * 3.0); // Scale to 0-3 range

    // Calculate the fractional part for interpolation
    float xFraction = warpedPosition.x * 3.0 - float(xIndex);
    float yFraction = warpedPosition.y * 3.0 - float(yIndex);

    // Get the control points
    vec2 p00 = u_meshPoints[yIndex * 4 + xIndex];     // Bottom-left
    vec2 p10 = u_meshPoints[yIndex * 4 + xIndex + 1]; // Bottom-right
    vec2 p01 = u_meshPoints[(yIndex + 1) * 4 + xIndex]; // Top-left
    vec2 p11 = u_meshPoints[(yIndex + 1) * 4 + xIndex + 1]; // Top-right

    // Perform bilinear interpolation
    vec2 interpolatedPosition = mix(mix(p00, p10, xFraction), mix(p01, p11, xFraction), yFraction);

    // Set the final position
    gl_Position = u_projection * u_view * u_model * vec4(interpolatedPosition, 0.0, 1.0);
    
    // Pass the texture coordinates to the fragment shader
    v_texCoord = a_texCoord;
    v_warpedPosition = interpolatedPosition; // Pass warped position for further processing
}