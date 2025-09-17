#include "renderer.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengles2.h>
#include <string.h>
#include <stdio.h>

static GLuint compile_shader(GLenum type, const char *src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { 
        char log[512]; 
        glGetShaderInfoLog(s, sizeof log, NULL, log); 
        fprintf(stderr, "Shader compilation error: %s\nSource:\n%s\n", log, src);
        return 0; 
    }
    return s;
}

static GLuint link_program(const char *vs, const char *fs) {
    GLuint v = compile_shader(GL_VERTEX_SHADER, vs);
    if (!v) return 0;
    
    GLuint f = compile_shader(GL_FRAGMENT_SHADER, fs);
    if (!f) { glDeleteShader(v); return 0; }
    
    GLuint p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f);
    glBindAttribLocation(p, 0, "aPos");
    glBindAttribLocation(p, 1, "aTex");
    glLinkProgram(p);
    
    GLint linked = GL_FALSE;
    glGetProgramiv(p, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[512];
        glGetProgramInfoLog(p, sizeof(log), NULL, log);
        fprintf(stderr, "Program linking error: %s\n", log);
        glDeleteProgram(p);
        glDeleteShader(v); glDeleteShader(f);
        return 0;
    }
    
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

static const char *VS =
    "attribute vec2 aPos;\n"
    "attribute vec2 aTex;\n"
    "varying vec2 vTex;\n"
    "void main(){ vTex=aTex; gl_Position=vec4(aPos*2.0-1.0,0.0,1.0); }\n";

// 4x4 control grid warping in fragment shader via bilinear blend of the 4 nearest control points
static const char *FS =
    "precision mediump float;\n"
    "uniform sampler2D uTex;\n"
    "uniform vec2 uMesh[16];\n"
    "varying vec2 vTex;\n"
    "vec2 warp(vec2 uv){\n"
    "  float x = clamp(uv.x, 0.0, 1.0) * 3.0;\n"
    "  float y = clamp(uv.y, 0.0, 1.0) * 3.0;\n"
    "  int ix = int(floor(x)); int iy = int(floor(y));\n"
    "  float fx = fract(x); float fy = fract(y);\n"
    "  int i00 = iy*4 + ix;\n"
    "  int i10 = iy*4 + min(ix+1,3);\n"
    "  int i01 = min(iy+1,3)*4 + ix;\n"
    "  int i11 = min(iy+1,3)*4 + min(ix+1,3);\n"
    "  vec2 p00 = uMesh[i00]; vec2 p10 = uMesh[i10];\n"
    "  vec2 p01 = uMesh[i01]; vec2 p11 = uMesh[i11];\n"
    "  return mix(mix(p00,p10,fx), mix(p01,p11,fx), fy);\n"
    "}\n"
    "void main(){ vec2 t = warp(vTex); gl_FragColor = texture2D(uTex, t); }\n";

static const char *FS_YUV =
    "precision mediump float;\n"
    "uniform vec2 uMesh[16];\n"
    "varying vec2 vTex;\n"
    "uniform sampler2D texY;\n"
    "uniform sampler2D texUV;\n"
    "vec2 warp(vec2 uv){\n"
    "  float x = clamp(uv.x, 0.0, 1.0) * 3.0;\n"
    "  float y = clamp(uv.y, 0.0, 1.0) * 3.0;\n"
    "  int ix = int(floor(x)); int iy = int(floor(y));\n"
    "  float fx = fract(x); float fy = fract(y);\n"
    "  int i00 = iy*4 + ix;\n"
    "  int i10 = iy*4 + min(ix+1,3);\n"
    "  int i01 = min(iy+1,3)*4 + ix;\n"
    "  int i11 = min(iy+1,3)*4 + min(ix+1,3);\n"
    "  vec2 p00 = uMesh[i00]; vec2 p10 = uMesh[i10];\n"
    "  vec2 p01 = uMesh[i01]; vec2 p11 = uMesh[i11];\n"
    "  return mix(mix(p00,p10,fx), mix(p01,p11,fx), fy);\n"
    "}\n"
    "void main(){\n"
    "  vec2 uv = warp(vTex);\n"
    "  float y = texture2D(texY, uv).r;\n"
    "  vec2 uvx = texture2D(texUV, uv).ra - vec2(0.5,0.5);\n"
    "  float r = y + 1.402 * uvx.y;\n"
    "  float g = y - 0.344136 * uvx.x - 0.714136 * uvx.y;\n"
    "  float b = y + 1.772 * uvx.x;\n"
    "  gl_FragColor = vec4(r,g,b,1.0);\n"
    "}\n";

bool renderer_init(renderer_t *r, int width, int height) {
    if (!r) return false; memset(r, 0, sizeof *r);
    r->width = width; r->height = height;
    r->program_rgba = link_program(VS, FS);
    r->program_yuv  = link_program(VS, FS_YUV);
    glGenTextures(1, &r->texture);
    glBindTexture(GL_TEXTURE_2D, r->texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // simple quad
    const float verts[] = {
        // pos      // tex
        0.f,0.f,    0.f,0.f,
        1.f,0.f,    1.f,0.f,
        1.f,1.f,    1.f,1.f,
        0.f,1.f,    0.f,1.f,
    };
    const GLushort idx[] = {0,1,2, 0,2,3};
    glGenBuffers(1, &r->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, r->vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glGenBuffers(1, &r->ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, r->ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);
    // Default 4x4 mesh is identity mapping
    for (int j=0;j<4;++j){ for(int i=0;i<4;++i){
        int k = j*4+i; r->mesh_points[k][0] = (float)i/3.0f; r->mesh_points[k][1] = (float)j/3.0f; }}
    glGenTextures(1, &r->texY);
    glBindTexture(GL_TEXTURE_2D, r->texY);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenTextures(1, &r->texUV);
    glBindTexture(GL_TEXTURE_2D, r->texUV);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    r->use_yuv = false;
    return true;
}

void renderer_set_mesh(renderer_t *r, const float points[16][2]) {
    if (!r || !points) return;
    memcpy(r->mesh_points, points, sizeof(r->mesh_points));
}

void renderer_upload_frame_rgba(renderer_t *r, const uint8_t *rgba, int stride) {
    if (!r || !rgba) return;
    glBindTexture(GL_TEXTURE_2D, r->texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, r->width, r->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
}

void renderer_upload_frame_nv12(renderer_t *r,
                                const uint8_t *y, int y_stride,
                                const uint8_t *uv, int uv_stride) {
    if (!r || !y || !uv) return;
    r->use_yuv = true;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, r->texY);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, r->width, r->height, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, y);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, r->texUV);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE_ALPHA, r->width/2, r->height/2, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, uv);
}

void renderer_draw(renderer_t *r) {
    if (!r) {
        fprintf(stderr, "[DEBUG] renderer_draw called with NULL renderer\n");
        return;
    }
    
    glViewport(0,0,r->width,r->height);
    glClearColor(0,0,0,1); glClear(GL_COLOR_BUFFER_BIT);
    
    GLenum err;
    while((err = glGetError()) != GL_NO_ERROR) {
        fprintf(stderr, "[DEBUG] GL error before draw: 0x%x\n", err);
    }
    
    if (r->use_yuv) {
        fprintf(stderr, "[DEBUG] Drawing with YUV program\n");
        glUseProgram(r->program_yuv);
        GLint yLoc = glGetUniformLocation(r->program_yuv, "texY");
        GLint uvLoc = glGetUniformLocation(r->program_yuv, "texUV");
        glUniform1i(yLoc, 0);
        glUniform1i(uvLoc, 1);
        // upload mesh uniform
        GLint meshLoc = glGetUniformLocation(r->program_yuv, "uMesh");
        glUniform2fv(meshLoc, 16, &r->mesh_points[0][0]);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, r->texY);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, r->texUV);
    } else {
        fprintf(stderr, "[DEBUG] Drawing with RGBA program\n");
        glUseProgram(r->program_rgba);
        GLint meshLoc = glGetUniformLocation(r->program_rgba, "uMesh");
        glUniform2fv(meshLoc, 16, &r->mesh_points[0][0]);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, r->texture);
    }
    
    glBindBuffer(GL_ARRAY_BUFFER, r->vbo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, r->ebo);
    GLint prog = r->use_yuv ? r->program_yuv : r->program_rgba;
    GLint aPos = glGetAttribLocation(prog, "aPos");
    GLint aTex = glGetAttribLocation(prog, "aTex");
    glEnableVertexAttribArray(aPos);
    glEnableVertexAttribArray(aTex);
    glVertexAttribPointer(aPos, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (const void*)0);
    glVertexAttribPointer(aTex, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (const void*)(2*sizeof(float)));
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);
    
    while((err = glGetError()) != GL_NO_ERROR) {
        fprintf(stderr, "[DEBUG] GL error after draw: 0x%x\n", err);
    }
}

void renderer_destroy(renderer_t *r) {
    if (!r) return;
    if (r->texture) glDeleteTextures(1, &r->texture);
    if (r->texY) glDeleteTextures(1, &r->texY);
    if (r->texUV) glDeleteTextures(1, &r->texUV);
    if (r->vbo) glDeleteBuffers(1, &r->vbo);
    if (r->ebo) glDeleteBuffers(1, &r->ebo);
    if (r->program_rgba) glDeleteProgram(r->program_rgba);
    if (r->program_yuv) glDeleteProgram(r->program_yuv);
}
