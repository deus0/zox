// Portals in a world with no terrain, a level of solid boxes (SolidBox): on their faces, but for a PortalProof one's
#define portal_box_side 0.02f       // metres into a box and out in front of it that are looked at
#define portal_box_step 0.125f      // between the places looked at

// does a quad overlap a portal in its world, but for one
static byte portal_overlaps(ecs* world, entity terrain, const quad3* q, entity except) {
    const float thick = 0.1f;
    const float side = 0.01f;     // two side by side don't
    const obb box = obb_new(q->position, q->rotation, (float3) { q->half.x - side, q->half.y - side, thick });
    byte overlaps = 0;
    zox_each_begin(Portal);
        if (overlaps || e == except || zox_get_link(world, e, TerrainLink) != terrain) {
            continue;
        }
        const quad3 other = portal_quad(world, e);
        const obb box2 = obb_new(other.position, other.rotation, (float3) { other.half.x, other.half.y, thick });
        float3 normal;
        float depth;
        overlaps = obb_contact(&box, &box2, &normal, &depth);
    zox_each_end();
    return overlaps;
}

// is a point in one of them, or in front of all: 0, 1, or 2 for a PortalProof one alone
static byte portal_in_boxes(ecs* world, const collider_boxes3* boxes, float3 point) {
    byte in = 0;
    for (int i = 0; i < boxes->count && in != 1; i++) {
        if (obb_contains(&boxes->boxes[i], point)) {
            in = zox_has(boxes->entities[i], PortalProof) ? 2 : 1;
        }
    }
    return in;
}

// all of a quad on boxes that take portals, nothing right in front of it
static byte portal_on_boxes(ecs* world, const collider_boxes3* boxes, const quad3* q) {
    const float2 half = { q->half.x - 0.01f, q->half.y - 0.01f };
    const int across = ceilf(half.x * 2 / portal_box_step), up = ceilf(half.y * 2 / portal_box_step);
    for (int y = 0; y <= up; y++) {
        for (int x = 0; x <= across; x++) {
            float3 p = { half.x * (2.0f * x / across - 1), half.y * (2.0f * y / up - 1), -portal_box_side };
            if (portal_in_boxes(world, boxes, quad3_world(q, p)) != 1) {
                return 0;
            }
            p.z = portal_box_side;
            if (portal_in_boxes(world, boxes, quad3_world(q, p))) {
                return 0;
            }
        }
    }
    return 1;
}

// back from where one fits towards where it was put, along one of its own ways, as far as it still fits
static quad3 portal_boxes_nearer(ecs* world, const collider_boxes3* boxes, quad3 fits, float3 back, entity except) {
    float moved = 0, step = 0.5f;
    for (int i = 0; i < 6; i++, step *= 0.5f) {
        quad3 at = fits;
        at.position = float3_add(fits.position, float3_scale(back, moved + step));
        moved += portal_on_boxes(world, boxes, &at) && !portal_overlaps(world, 0, &at, except) ? step : 0;
    }
    fits.position = float3_add(fits.position, float3_scale(back, moved));
    return fits;
}

// as portal_surface_fit: right where it's put if it fits there, else moved no further than it has to
static byte portal_boxes_fit(ecs* world, quad3* q, float step, entity except) {
    collider_boxes3 boxes = collider_boxes3_gather(world);
    const int across = q->half.x / step + 0.01f, up = q->half.y / step + 0.01f;
    float nearest = FLT_MAX;
    quad3 best = *q;
    for (int y = -up; y <= up; y++) {
        for (int x = -across; x <= across; x++) {
            const float away = hypotf(x, y);
            quad3 at = *q;
            at.position = quad3_world(q, (float3) { x * step, y * step, 0 });
            if (away < nearest && portal_on_boxes(world, &boxes, &at) && !portal_overlaps(world, 0, &at, except)) {
                nearest = away;
                best = at;
            }
        }
    }
    if (nearest > 0 && nearest < FLT_MAX) {
        const float3 back = quad3_local(&best, q->position);
        const float3 right = float4_rotate_float3(q->rotation, (float3) { back.x, 0, 0 }), over = float4_rotate_float3(q->rotation, (float3) { 0, back.y, 0 });
        best = portal_boxes_nearer(world, &boxes, best, right, except);
        best = portal_boxes_nearer(world, &boxes, best, over, except);
    }
    collider_boxes3_dispose(&boxes);
    *q = best;
    return nearest < FLT_MAX;
}

// is there room for a body among them
static byte portal_boxes_clear(ecs* world, const obb* box) {
    collider_boxes3 boxes = collider_boxes3_gather(world);
    byte clear = 1;
    for (int i = 0; i < boxes.count && clear; i++) {
        float3 normal;
        float depth;
        clear = !obb_contact(box, &boxes.boxes[i], &normal, &depth);
    }
    collider_boxes3_dispose(&boxes);
    return clear;
}
