static inline byte zox_gpu_extension_supported(const char* name) {
    int count = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    for (int i = 0; i < count; i++) {
        const char* extension = (const char*) glGetStringi(GL_EXTENSIONS, i);
        if (extension && !strcmp(extension, name)) {
            return 1;
        }
    }
    return 0;
}
