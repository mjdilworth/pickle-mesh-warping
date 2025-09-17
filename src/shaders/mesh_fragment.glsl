#version 300 es
precision mediump float;

in vec2 v_texcoord; // Texture coordinates passed from the vertex shader
in vec2 v_mesh_coords; // Mesh coordinates for warping

out vec4 fragColor; // Output color of the fragment

uniform sampler2D u_texture; // The texture to sample from
uniform mat4 u_warp_matrix; // Matrix for mesh warping

void main() {
    // Apply the warp transformation to the texture coordinates
    vec2 warped_coords = (u_warp_matrix * vec4(v_mesh_coords, 0.0, 1.0)).xy;
    
    // Sample the texture using the warped coordinates
    fragColor = texture(u_texture, warped_coords);
}