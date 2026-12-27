byte bmp_transparency_hack = 1;

// its headers: graphics/fun/bmp.c

byte load_texture_from_bmp(
    const char *path,
    TextureData *data,
    int2 *size)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        zox_loge("Error: fopen failed: %s", path);
        return 0;
    }
    BMPFileHeader file;
    if (fread(&file, sizeof(file), 1, f) != 1) {
        zox_loge("Error: failed to read BMP file header: %s", path);
        fclose(f);
        return 0;
    }
    if (file.bfType != 0x4D42) { // 'BM'
        zox_loge("Error: not a BMP file: %s", path);
        fclose(f);
        return 0;
    }
    BMPInfoHeader info;
    if (fread(&info, sizeof(info), 1, f) != 1) {
        zox_loge("Error: failed to read BMP info header: %s", path);
        fclose(f);
        return 0;
    }
    if (info.biCompression != 0) {
        zox_loge("Error: compressed BMP not supported: %s", path);
        fclose(f);
        return 0;
    }
    if (info.biBitCount != 24 && info.biBitCount != 32) {
        zox_loge("Error: only 24/32-bit BMP supported: %s", path);
        fclose(f);
        return 0;
    }
    // check every count against the file before any state changes: a cut off or damaged file
    //  is refused with one error, and the texture and size given keep what they held
    if (info.biWidth <= 0) {
        zox_loge("Error: BMP width not positive: %i [%s]", info.biWidth, path);
        fclose(f);
        return 0;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        zox_loge("Error: failed to seek to end of BMP: %s", path);
        fclose(f);
        return 0;
    }
    long long file_size = ftell(f);
    if (file_size < 0) {
        zox_loge("Error: failed to get BMP file size: %s", path);
        fclose(f);
        return 0;
    }
    // a negative height is top down; -INT_MIN doesn't fit an int, so its count is held wide
    long long height = info.biHeight;
    byte flip = 0;
    if (height < 0) {
        height = -height;
        flip = 1;
    }
    int width = info.biWidth;
    if (height == 0 || height > INT_MAX) {
        zox_loge("Error: BMP height not a count: %i [%s]", info.biHeight, path);
        fclose(f);
        return 0;
    }
    if ((long long) width * height > INT_MAX) {
        zox_loge("Error: BMP pixel count overflows: %ix%i [%s]", width, (int) height, path);
        fclose(f);
        return 0;
    }
    // the file must hold its pixels: the offset the header gives to them, and every padded row
    if (file.bfOffBits > file_size) {
        zox_loge("Error: BMP pixel data starts past its end: %u of %lld [%s]", file.bfOffBits, file_size, path);
        fclose(f);
        return 0;
    }
    int bytes_per_pixel = info.biBitCount / 8;
    long long row_padded = ((long long) width * bytes_per_pixel + 3) / 4 * 4;
    long long pixels = file_size - file.bfOffBits;
    if (row_padded > pixels / height) {
        zox_loge("Error: BMP rows don't fit its bytes: %s", path);
        fclose(f);
        return 0;
    }
    // every count checked: now the state changes
    size->x = width;
    size->y = (int) height;
    resize_TextureData(data, (uint)(width * height));
    if (fseek(f, file.bfOffBits, SEEK_SET) != 0) {
        zox_loge("Error: failed to seek to pixel data: %s", path);
        fclose(f);
        return 0;
    }
    byte *row = (byte*) zox_malloc(row_padded);
    if (!row) {
        zox_loge("Error: malloc failed: %s", path);
        fclose(f);
        return 0;
    }
    // zox_log("+ Loading BMP: %s - flip [%i], bytes_per_pixel [%i]", path, flip, bytes_per_pixel);
    for (int y = 0; y < height; y++) {
        if (fread(row, 1, row_padded, f) != (size_t)row_padded) {
            zox_loge("Error: failed to read BMP row: %s", path);
            zox_free(row);
            fclose(f);
            return 0;
        }

        int dst_y = flip ? (height - 1 - y) : y;
        color *dst = data->value + dst_y * width;

        for (int x = 0; x < width; x++) {
            byte b = row[x * bytes_per_pixel + 0];
            byte g = row[x * bytes_per_pixel + 1];
            byte r = row[x * bytes_per_pixel + 2];
            byte a = (bytes_per_pixel == 4) ? row[x * bytes_per_pixel + 3] : 255;

            // zox_log("RGB [%ix%ix%i]", r, g, b);
            if (bmp_transparency_hack && bytes_per_pixel == 3) {
                if (r == 0 && g == 0 && b == 0) {
                    a = 0;
                } else if (r == 0 && g == 255 && b == 255) {
                    r = 0;
                    g = 0;
                    b = 0;
                }
            }

            // assuming color = 0xAARRGGBB or similar 4-byte layout
            ((byte*)&dst[x])[0] = r;
            ((byte*)&dst[x])[1] = g;
            ((byte*)&dst[x])[2] = b;
            ((byte*)&dst[x])[3] = a;
        }
    }
    zox_free(row);
    fclose(f);
    return 1;
}
