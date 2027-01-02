// a box of bytes the shaders read by place, rgba, no filter: 0 where there are none (gles2)
static inline guint zox_gpu_texture3_make(int3 size, const void* rgba) {
#ifdef zox_gles2
    (void) size;
    (void) rgba;
    return 0;
#else
    guint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_3D, id);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8, size.x, size.y, size.z, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_3D, 0);
    return id;
#endif
}

static inline void zox_gpu_bind_texture3(guint id) {
#ifndef zox_gles2
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_3D, id);
#endif
}

static inline void zox_gpu_dispose_texture3(guint id) {
    glDeleteTextures(1, &id);
}
