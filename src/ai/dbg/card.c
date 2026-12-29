// what one npc is up to (says.c), written over it for who looks: a player over who they inspect in the editor, else the last they looked at,
//  a film's camera over the one it goes along with
//  - who looks holds which npc (NpcViewed) and its card (NpcCardLink), the npc nothing
#define npc_look_range 24.0f    // metres it can be picked from
#define npc_card_font 16
#define npc_card_pad 14
#define npc_card_line 0.12f     // metres, a line

zox_tag(NpcViewed);         // from who looks, and from the card's text, to the npc
zox_tag(NpcCardLink);       // from who looks to the card
zox_tag(NpcCard);           // a card
zox_tag(NpcCardText);

// who a player looks at: what's in the middle of their view
static entity npc_looked_at(ecs* world, entity player) {
    const entity character = zox_get_link(world, player, CharacterLink);
    const entity terrain = zox_valid(character) ? zox_get_link(world, character, TerrainLink) : 0;
    if (!zox_valid(terrain) || !zox_valid(zox_get_link(world, player, CameraLink))) {
        return 0;
    }
    float3 from, way;
    raycast_aim(world, raycaster_of(world, character), &from, &way);
    RaycastVoxelData data = { 0 };
    return raycast_terrain(world, character, terrain, from, way, npc_look_range, &data) == rayhit_character ? data.chunk : 0;
}

static entity npc_inspected(ecs* world, entity player) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity inspector = zox_valid(canvas) ? get_canvas_inspector(world, canvas) : 0;
    return inspector ? zox_getv(inspector, Target) : 0;
}

void npc_look_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        entity npc = npc_inspected(world, e);
        npc = zox_valid(npc) && zox_has(npc, Npc) ? npc : npc_looked_at(world, e);
        if (zox_valid(npc) && zox_has(npc, Npc) && zox_get_link(world, e, NpcViewed) != npc) {
            zox_set_link(world, e, NpcViewed, npc);
        }
    }
    zox_sys_on_end();
} zoxd_system(npc_look_system);

static entity npc_card_spawn(ecs* world, entity npc) {
    char text[npc_says_length];
    const int lines = npc_says(world, npc, text, sizeof(text));
    const entity terrain = zox_get_link(world, npc, TerrainLink);
    const entity realm = zox_valid(terrain) ? zox_get_parent(world, terrain) : 0;
    const color fill = find_color(world, realm, zox_id(ColorBase), zox_id(ColorDark), zox_id(ColorMuted), color_black);
    const color line = find_color(world, realm, zox_id(ColorBase), zox_id(ColorMid), zox_id(ColorMuted), color_gray);
    const color font = find_color(world, realm, zox_id(ColorBase), zox_id(ColorLight), zox_id(ColorMuted), color_white);
    const int2 size = { npc_says_line * npc_card_font + npc_card_pad * 2, lines * (npc_card_font + default_line_padding) + npc_card_pad * 2 };
    const entity2 card = spawn_box3(world, text, npc_card_font, size, byte2_single(npc_card_pad), zox_alignment_top_left, fill, line, font, font,
        npc_card_line * size.y / (npc_card_font + default_line_padding), npc, overhead_card, prefab_text3_mapped);
    zox_add(card.x, NpcCard);
    zox_add(card.y, NpcCardText);
    zox_set_link(world, card.y, NpcViewed, npc);
    return card.x;
}

// each who looks has a card over who they look at, the last one's gone
void npc_card_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity npc = zox_get_link(world, e, NpcViewed), card = zox_get_link(world, e, NpcCardLink);
        if (!zox_valid(npc) || (zox_valid(card) && zox_get_link(world, card, FollowTargetLink) == npc)) {
            continue;
        }
        if (zox_valid(card)) {
            zox_delete(card);
        }
        zox_set_link(world, e, NpcCardLink, npc_card_spawn(world, npc));
    }
    zox_sys_on_end();
} zoxd_system(npc_card_system);

void npc_card_text_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(TextData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(TextData, data);
        const entity npc = zox_get_link(world, e, NpcViewed);
        char text[npc_says_length];
        if (zox_valid(npc) && npc_says(world, npc, text, sizeof(text)) && set_text_component(data, text)) {
            zox_add(e, Refresh);
        }
    }
    zox_sys_on_end();
} zoxd_system(npc_card_text_system);

// --npc-says: the same words into the log every npc_says_every seconds, of who each camera goes along with, by the realm's hour
#define npc_says_every 2.0

static void npc_says_log(ecs* world, entity npc) {
    char text[npc_says_length];
    const entity terrain = zox_get_link(world, npc, TerrainLink), realm = zox_valid(terrain) ? zox_get_parent(world, terrain) : 0;
    const int minute = zox_valid(realm) ? (int) (sun_time_of_day(zox_getv(realm, ClockTime), sun_day_length, sun_day_start) * 24 * 60) : 0;
    zox_log("[npc] %02i:%02i %lu", minute / 60, minute % 60, npc);
    npc_says(world, npc, text, sizeof(text));
    for (char* rest = text, *line; (line = strtok_r(rest, "\n", &rest));) {
        zox_log("[npc]   %s", line);
    }
}

void npc_says_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count && floor(zox_current_time / npc_says_every) != floor((zox_current_time - zox_delta_time) / npc_says_every); i++) {
        const entity npc = zox_get_link(world, it->entities[i], NpcViewed);
        if (zox_valid(npc)) {
            npc_says_log(world, npc);
        }
    }
    zox_sys_on_end();
} zoxd_system(npc_says_system);
