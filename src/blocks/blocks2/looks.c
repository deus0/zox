// A 2D block's looks: pictures of it, its children (their ChildIndex the look), its PlaceRules say which goes where
//  - a tile is drawn as four quarters, each by its own corner's rules. So five pictures do every way its sides can be open:
//    a quarter with both its sides open is from the picture open all round, one with its top open from the one open above and below..
//  - they're one graph's, told their sides (TextureOpen), so what's drawn meets across the quarters
#define block2_span 2        // a picture is this many tiles each way: what's on it repeats every other tile, a tile of it by its place
enum {
    block2_look_plain,
    block2_look_all,        // both sides of its corner open
    block2_look_level,      // above or below
    block2_look_pillar,     // left or right
    block2_look_inside,     // only past its corner
    block2_look_odd,        // plain, now and then
    block2_look_odd_level,  // level, now and then
    block2_look_spill_level,    // of its kind over the tile above or below, of another (its graph's spill node), cut to a ragged band
    block2_look_spill_pillar,   // left or right
    block2_looks
};

static const PlaceRule block2_side_rules[] = {
    { { { { 1, 0, 0 }, place_open }, { { 0, 1, 0 }, place_open } }, 2, block2_look_all },
    { { { { 0, 1, 0 }, place_open } }, 1, block2_look_level },
    { { { { 1, 0, 0 }, place_open } }, 1, block2_look_pillar },
    { { { { 1, 1, 0 }, place_open } }, 1, block2_look_inside }
};

// block's rules: its look by its open sides, an odd one in a hundred by chance (0 none) where all of it would be plain, or level
void set_block2_looks(ecs* world, entity block, byte odd, byte odd_level) {
    PlaceRules rules = { 0 };
    initialize_PlaceRules(&rules, 4 + (odd > 0) + (odd_level > 0));
    PlaceRule* at = rules.value;
    if (odd_level) {
        *at++ = (PlaceRule) { { { { 0, 1, 0 }, place_open }, { { 1, 0, 0 }, place_solid }, { { -1, 0, 0 }, place_solid } }, 3, block2_look_odd_level, odd_level };
    }
    memcpy(at, block2_side_rules, sizeof(block2_side_rules));
    at += 4;
    if (odd) {
        PlaceRule rule = { .look = block2_look_odd, .chance = odd };
        for (int i = 0; i < 9; i++) {
            if (i != 4) {
                rule.asks[rule.count++] = (PlaceAsk) { { i % 3 - 1, i / 3 - 1, 0 }, place_solid };
            }
        }
        *at = rule;
    }
    zox_set_ptr(block, PlaceRules, rules);
    dispose_PlaceRules(&rules);
}

// the sides open in look's picture
static byte block2_look_open(byte look) {
    const byte across = texture_open_left | texture_open_right, up = texture_open_bottom | texture_open_top;
    return look == block2_look_all ? across | up : look == block2_look_level || look == block2_look_odd_level ? up :
        look == block2_look_pillar ? across : look == block2_look_inside ? texture_open_corners : 0;
}

// the sides look lies over another kind from, 0 for a tile's own
static byte block2_look_spill(byte look) {
    return look == block2_look_spill_level ? texture_open_bottom | texture_open_top :
        look == block2_look_spill_pillar ? texture_open_left | texture_open_right : 0;
}
