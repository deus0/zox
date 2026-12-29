// a file written whole or not at all: beside the old one first, in its place once every byte is in. A full disk, or a crash as it's
//  written, leaves the old one as it was (tst file_whole)
//  - FILE* file = zox_file_begin(path); fprintf(file, ..); if (!zox_file_end(file, path)) { it's as it was }

#ifdef zox_windows
#define save_file_rename_info_ex ((FILE_INFO_BY_HANDLE_CLASS) 22)     // FileRenameInfoEx, hidden by our older target

// Replace a file that's still open and locked, as rename does elsewhere (MoveFileEx refuses to). NTFS from Windows 10 1709.
static byte zox_file_replace_open(const char* temporary, const char* path) {
    WCHAR name[MAX_PATH], full[MAX_PATH];
    if (!MultiByteToWideChar(CP_ACP, 0, path, -1, name, MAX_PATH)) return 0;
    const DWORD length = GetFullPathNameW(name, MAX_PATH, full, NULL);
    if (!length || length >= MAX_PATH) return 0;
    const size_t bytes = length * sizeof(WCHAR);
    const size_t size = sizeof(FILE_RENAME_INFO) + bytes;
    FILE_RENAME_INFO* info = calloc(1, size);
    if (!info) return 0;
    info->Flags = FILE_RENAME_FLAG_REPLACE_IF_EXISTS | FILE_RENAME_FLAG_POSIX_SEMANTICS;
    info->FileNameLength = (DWORD) bytes;
    memcpy(info->FileName, full, bytes);
    HANDLE file = CreateFileA(temporary, DELETE | SYNCHRONIZE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    const byte done = file != INVALID_HANDLE_VALUE &&
        SetFileInformationByHandle(file, save_file_rename_info_ex, info, (DWORD) size);
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    free(info);
    return done;
}
#endif

byte zox_file_replace(const char* temporary, const char* path) {
#ifdef zox_windows
    return zox_file_replace_open(temporary, path) ||
        MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(temporary, path) == 0;
#endif
}

#define zox_file_new ".new"

FILE* zox_file_begin(const char* path) {
    char temporary[1024];
    return snprintf(temporary, sizeof(temporary), "%s" zox_file_new, path) < (int) sizeof(temporary) ? fopen(temporary, "wb") : NULL;
}

byte zox_file_end(FILE* file, const char* path) {
    char temporary[1024];
    snprintf(temporary, sizeof(temporary), "%s" zox_file_new, path);
    const byte written = !ferror(file) && fflush(file) == 0;
    if (fclose(file) == 0 && written && zox_file_replace(temporary, path)) {
        return 1;
    }
    zox_loge("couldn't write [%s], it's kept as it was: %s", path, strerror(errno));
    remove(temporary);
    return 0;
}
