zox_tag(Saver);
zox_tag(Saved);
zox_tag(SavedLink);
zox_tag(SaveApart);              // kept in a journal of its own: others' links to it aren't saved in theirs
zox_tag(SavePrefabSource);
zoxc_byte(SaveLod);
zox_tag(Asset);
zox_tag(AssetLink);
zox_tag(FileType);
zoxc_fixed_string(FileExtension, 16);
zox_tag(FileKeepExtension);
zox_tag(FileUseRaw);
zox_tag(FileTypeLink);
zox_tag(FileManager);
zox_tag(FilesReady);
zox_tag(SettingNoSaves);
// Events
zox_tag(Loaded);
zox_tag(Edited);
zox_tag(SaveDirty);
zox_tag(Saving);
zox_tag(FolderPathLink); // Link our entities to realm for folder path
zoxc_fixed_string(FolderPath, 512);
zox_tag(FolderBegun);            // on a realm that ran without a folder and has one now: each module that saves begins there with what it has. Taken off by
                                //  the last to (chunks3/edits/eve/folder.c)
zoxc_fixed_string(SaveGamePath, 32); // TODO: Reduce this size for FilePaths
zoxc(FileLink, FILE*);
zox_tag(SaveWatched);
// waits for a persistent ID, given at the save phase (sys/identify.c): a new member of a persistent tree
zox_tag(SaveIdentify);

typedef struct {
    trees_notes notes;
    long committed;
    byte detail;
    byte failed;
#ifdef zox_tests
    int worker;
    double sync_ms;
#endif
} save_journal_state;

zoxc_dest(SaveJournal, save_journal_state*);

static void on_destroyed_SaveJournal(iter* it) {
    zox_sys_begin();
    zox_sys_out(SaveJournal);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(SaveJournal, journal);
        if (journal->value) {
            free(journal->value->notes.fields);
            free(journal->value->notes.branches);
            free(journal->value);
            journal->value = NULL;
        }
    }
}

// closes its handle when removed or its entity deleted (zoxd_dest)
void on_destroyed_FileLink(iter* it) {
    zox_sys_begin();
    zox_sys_out(FileLink);
    for (int i = 0; i < it->count; i++) {
        zox_sys_o(FileLink, ptr);
        if (ptr->value) {
            if (fclose(ptr->value)) {
                zox_loge("Failed to close file (FileLink)");
            }
        }
        ptr->value = 0;
    }
}

void zox_components_saves(ecs* world) {
    zoxd_tag(Saver);
    zoxd_tag(Saved);
    zoxd_tag(SavedLink);
    zoxd_tag(SaveApart);
    zoxd_nf_link(SavePrefabSource);
    zoxd_tag(SaveWatched);
    zoxd_tag(SaveIdentify);
    zoxd_byte(SaveLod);
    zox_add(zox_id(ID), Saved);
    zoxd_tag(Asset);
    zoxd_nf_link(AssetLink);
    zoxd_tag(FileType);
    zoxd_fixed_string(FileExtension);
    zoxd_tag(FileKeepExtension);
    zoxd_tag(FileUseRaw);
    zoxd_nf_link(FileTypeLink);
    zoxd_tag(FileManager);
    zoxd_tag(FilesReady);
    zoxd_tag(SettingNoSaves);
    // Events
    zoxd_nf_tag(Loaded);
    zoxd_tag(Edited);
    zoxd_tag(SaveDirty);
    zoxd_nf_tag(Saving);
    zoxd_nf_link(FolderPathLink);
    zoxd_fixed_string(FolderPath);
    zoxd_tag(FolderBegun);
    zoxd_fixed_string(SaveGamePath);
    zoxd(FileLink);
    zoxd_not_inherited(FileLink);
    zox_observe_disabled(on_destroyed_FileLink, EcsOnRemove, [out] FileLink);
    zoxd(SaveJournal);
    zoxd_not_inherited(SaveJournal);
    zox_observe_disabled(on_destroyed_SaveJournal, EcsOnRemove, [out] SaveJournal);
}
