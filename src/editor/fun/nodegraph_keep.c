// A graph drawn again keeps what's there: each part has a key (NodegraphKey), what it is and what it's of. Asked for again it's
//  the same element, moved, sized, coloured and worded as it's now; only what wasn't there spawns, only what's gone is deleted.
//  What respawned was blank till its textures were drawn: the whole view blinked at a click
//  - nodegraph_keep_begin, then the parents whose parts there are (nodegraph_keep_from), the drawing, nodegraph_keep_end
//  - in a part's spawn: nodegraph_keep by its key, else it's spawned and nodegraph_keyed. Outside a redraw (a menu's items)
//    nothing's kept or keyed, and what has no key goes at the next redraw
enum {
    nodegraph_kind_button = 1,
    nodegraph_kind_tag,
    nodegraph_kind_field,
    nodegraph_kind_toggle,
    nodegraph_kind_options,
    nodegraph_kind_caption,
    nodegraph_kind_socket,
    nodegraph_kind_card,
    nodegraph_kind_well,
    nodegraph_kind_image,
    nodegraph_kind_wave,
    nodegraph_kind_wire,
    nodegraph_kind_panel,       // the variables' panel's from here (ins/variables.c)
    nodegraph_kind_search,
    nodegraph_kind_area,
    nodegraph_kind_row,
    nodegraph_kind_dot,
    nodegraph_kind_arrow
};

typedef struct {
    lint key;
    entity e;
    uint order;     // as it was found: those alike are asked for in the order they were made
    byte used;
} NodegraphKept;

zoxel_dynamic_array(NodegraphKept)

static NodegraphKept_array_d* nodegraph_kept = NULL;    // only from a redraw's begin to its end, in one call
static byte nodegraph_kept_sorted;

// fnv-1a
static lint nodegraph_key_add(lint key, ulong value) {
    ulong hash = (ulong) key;
    for (int i = 0; i < 8; i++) {
        hash = (hash ^ (value >> (i * 8) & 255)) * 0x100000001B3ull;
    }
    return (lint) hash;
}

static lint nodegraph_key(byte kind, entity of, entity by, int more) {
    lint key = nodegraph_key_add((lint) 0xCBF29CE484222325ull, kind);
    key = nodegraph_key_add(key, of);
    key = nodegraph_key_add(key, by);
    return nodegraph_key_add(key, (ulong) more);
}

static int nodegraph_kept_compare(const void* a, const void* b) {
    const NodegraphKept* x = a, *y = b;
    return x->key != y->key ? (x->key < y->key ? -1 : 1) : x->order < y->order ? -1 : 1;
}

static void nodegraph_keep_begin() {
    nodegraph_kept = create_NodegraphKept_array_d(initial_dynamic_array_size);
    nodegraph_kept_sorted = 0;
}

// parent's parts, or those with tag if it's not 0. A view's grid stays
static void nodegraph_keep_from(ecs* world, entity parent, entity tag) {
    iter it = zox_children(world, parent);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (!zox_has(e, PanGridPeriod) && (!tag || zox_has_id(e, tag))) {
                const NodegraphKey* key = zox_get(e, NodegraphKey);
                NodegraphKept_array_d_add(nodegraph_kept,
                    ((NodegraphKept) { key ? key->value : 0, e, (uint) nodegraph_kept->size, 0 }));
            }
        }
    }
    nodegraph_kept_sorted = 0;
}

// the part with a key, not asked for yet: 0 if there's none
static entity nodegraph_keep(ecs* world, lint key) {
    if (!nodegraph_kept) {
        return 0;
    }
    if (!nodegraph_kept_sorted) {
        qsort(nodegraph_kept->data, nodegraph_kept->size, sizeof(NodegraphKept), nodegraph_kept_compare);
        nodegraph_kept_sorted = 1;
    }
    size_t low = 0, high = nodegraph_kept->size;
    while (low < high) {
        const size_t middle = (low + high) / 2;
        if (nodegraph_kept->data[middle].key < key) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    for (; low < nodegraph_kept->size && nodegraph_kept->data[low].key == key; low++) {
        NodegraphKept* kept = &nodegraph_kept->data[low];
        if (!kept->used && zox_valid(kept->e)) {
            kept->used = 1;
            return kept->e;
        }
    }
    return 0;
}

static void nodegraph_keyed(ecs* world, entity e, lint key) {
    if (nodegraph_kept) {
        zox_setv(e, NodegraphKey, key);
    }
}

// what wasn't asked for goes
static void nodegraph_keep_end(ecs* world) {
    for (size_t i = 0; i < nodegraph_kept->size; i++) {
        const NodegraphKept kept = nodegraph_kept->data[i];
        if (!kept.used && zox_valid(kept.e)) {
            zox_delete(kept.e);
        }
    }
    dispose_NodegraphKept_array_d(nodegraph_kept);
    nodegraph_kept = NULL;
}

// a kept one at a place and a size, zoom 1's (size zero: as it was); its text fits it
static void nodegraph_keep_place(ecs* world, entity e, int2 at, int2 size) {
    const PanBase* base = zox_get(e, PanBase);
    if (base) {
        const int4 old = base->value, now = { at.x, at.y, size.x ? size.x : old.z, size.x ? size.y : old.w };
        if (!int4_equals(old, now)) {
            zox_setm(e, PanBase, now);      // placed by it at the view's zoom (pan_view_apply)
        }
    } else {
        if (!int2_equals(zox_getv(e, LayoutPosition), at)) {
            zox_setv(e, LayoutPosition, at);
        }
        if (size.x && !int2_equals(zox_getv(e, LayoutSize), size)) {
            zox_setv(e, LayoutSize, size);
            zox_add(e, LayoutSizeDirty);
        }
    }
    const entity text = size.x ? zox_get_child_by_id(world, e, zox_id(TextFit)) : 0;
    if (!text) {
        return;
    }
    if (zox_has(text, PanFontSize)) {
        zox_setm(text, PanFontSize, ((int2) { zox_getv(text, PanFontSize).x, size.x }));
    } else if (zox_getv(text, TextFitWidth) != size.x) {
        zox_setv(text, TextFitWidth, size.x);
    }
}

// not what's being typed in
static void nodegraph_keep_label(ecs* world, entity e, const char* label) {
    const entity text = e == input_field_focus ? 0 : zox_get_child_by_id(world, e, zox_id(TextFit));
    if (text) {
        set_entity_text(world, text, label);
    }
}

static void nodegraph_keep_role(ecs* world, entity e, entity role) {
    const entity style = element_style(world, role);
    if (style && zox_get_link(world, e, ElementStyleLink) != style) {
        zox_set_link(world, e, ElementStyleLink, style);
        restyle_element(world, e, style);
    }
}

static void nodegraph_keep_colors(ecs* world, entity e, color fill, color outline) {
    const byte rests = zox_has(e, ElementOutlineColor) && zox_has(e, ElementFillColor);     // pointed at it's another
    if (color_equals(rests ? zox_getv(e, ElementFillColor) : zox_getv(e, FillColor), fill) &&
        color_equals(rests ? zox_getv(e, ElementOutlineColor) : zox_getv(e, OutlineColor), outline)) {
        return;
    }
    zox_setv(e, FillColor, fill);
    zox_setv(e, OutlineColor, outline);
    if (rests) {
        zox_setv(e, ElementFillColor, fill);
        zox_setv(e, ElementOutlineColor, outline);
    }
    texture_recolor(world, e);
}

// its picture, the old one till it's uploaded
static void nodegraph_keep_pixels(ecs* world, entity e, int2 size, const TextureData* pixels) {
    const TextureData* old = zox_get(e, TextureData);
    if (old && pixels && old->length == pixels->length && int2_equals(zox_getv(e, TextureSize), size) &&
        !memcmp(old->value, pixels->value, pixels->length * sizeof(color))) {
        return;
    }
    if (pixels && pixels->length) {
        zox_set_ptr(e, TextureData, *pixels);
        zox_setv(e, TextureSize, size);
        zox_add(e, TextureDirty);
    }
}
