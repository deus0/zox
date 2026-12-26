// A stat layout: how an npc's levels over its kind's are shared out over its stats (levels_raise_system), so two of a
//  level aren't the same: one tough, one strong, one quick, one clever
//  - from its seed (0: an even one), each share of a level, 1 on average: what one gains another loses
#define stat_layout_least 0.4f     // before they're evened out, to stat_layout_most
#define stat_layout_most 1.6f
typedef struct {
    float body;         // health (energy and mana are its level's, whoever it is)
    float strength;     // damage
    float quickness;    // agility, speed
    float mind;         // intelligence
} StatLayout;

static inline StatLayout stat_layout(uint seed) {
    if (!seed) {
        return (StatLayout) { 1, 1, 1, 1 };
    }
    float shares[4], total = 0;
    uint rng = seed_stream(seed, 4207);
    for (byte i = 0; i < 4; i++) {
        shares[i] = seed_rangef(seed_next(&rng), stat_layout_least, stat_layout_most);
        total += shares[i];
    }
    const float even = 4 / total;
    return (StatLayout) { shares[0] * even, shares[1] * even, shares[2] * even, shares[3] * even };
}
