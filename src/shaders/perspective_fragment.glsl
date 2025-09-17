#version 300 es
precision mediump float;

in vec2 v_texcoord; // Texture coordinates from the vertex shader
in vec2 v_warped_position; // Warped position from the vertex shader

uniform sampler2D u_texture; // The texture to sample from
uniform mat4 u_perspective_matrix; // Perspective transformation matrix

out vec4 fragColor; // Output color of the fragment

void main() {
    // Apply perspective transformation to the warped position
    vec4 transformed_position = u_perspective_matrix * vec4(v_warped_position, 0.0, 1.0);
    
    // Normalize the coordinates for texture sampling
    vec2 texcoord = transformed_position.xy / transformed_position.w;
    
    // Sample the texture
    fragColor = texture(u_texture, texcoord);
}