// the xp a level after one of `most` takes
static inline float experience_max_next(float most) {
    return (int) (most * experience_max_multiplier);
}

// the xp a level takes to its next
static inline float experience_max_at(float level) {
    float most = zox_experience_max_start;
    for (int i = 1; i < (int) level; i++) {
        most = experience_max_next(most);
    }
    return most;
}
