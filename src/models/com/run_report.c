typedef struct {
    uint attempts, fallbacks, failures;
    uint hierarchy_solved, hierarchy_skipped;
    size_t peak_wave_bytes;
    double wfc_ms;
    uint feature_sites, feature_matches, feature_on_site, solid, largest_piece;
    uint structure_overlap, structure_union;
    uint64_t occupancy_hash;
    const char* stage_folder;   // borrowed from the CLI request for the lifetime of its run
    byte stage_export_failed;
} ModelRunReport;
zoxc_custom(ModelRunReport);
