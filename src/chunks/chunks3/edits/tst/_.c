#include "file.c"

void zox_tsts_chunks3edits() {
    zox_tst_add("chunk_edits_file", zox_tst_chunk_edits_file_ready, zox_tst_chunk_edits_file_check, 5);
    zox_tst_set_setup("chunk_edits_file", NULL, 1);
    zox_tst_set_manual("chunk_edits_file");
}
