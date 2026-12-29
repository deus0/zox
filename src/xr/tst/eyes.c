// The eyes inside the body, for the XR body's tests (look_down, lean): each frame the eyes (on the body, fun/body.c)
//  against every part of it, each bone's box (rendering3/fun/bone.c): inside one, the player sees into their own body. Its head
//  isn't drawn while the eyes are in it, so it may be
//  - the eyes' near plane sees in before they're in: within zox_tst_xr_eyes_near of a box counts
#define zox_tst_xr_eyes_near 0.01f
float zox_tst_xr_eyes_worst = -99;      // the most the eyes were in a part, metres (under 0: out of them all)
char zox_tst_xr_eyes_part[64] = "";     // that part, and what the body was doing
int zox_tst_xr_eyes_inside = 0;         // frames inside one

// the eyes against the body this frame, while it's doing what (logged with the worst)
void zox_tst_xr_eyes_measure(ecs* world, const char* doing) {
    const entity character = xr_body_character(world);
    const entity skeleton = zox_valid(character) ? get_skeleton(world, character) : 0;
    xr_body_frame frame;
    if (!zox_valid(skeleton) || !xr_body_frame_get(world, xr_camera, xr_head_now_rotation, xr_head_now_position, &frame)) {
        return;
    }
    const float3 eye = xr_body_frame_point(frame, xr_head_now_position);
    const float scale = zox_has(character, Scale1) ? zox_getv(character, Scale1) : 1;
    const BoneLinks* bones = zox_get(skeleton, BoneLinks);
    float worst = -99;
    entity worst_bone = 0;
    for (int i = 0; bones && i < bones->length; i++) {
        const entity bone = bones->value[i];
        if (!zox_valid(bone)) {
            continue;
        }
        // the head and what's on it may be behind the eyes: a part round them isn't drawn (rendering3/fun/bone.c)
        if (zox_has(bone, HeadBone) && bone_round_eyes(world, bone, eye, scale)) {
            continue;
        }
        const float in = bone_depth(world, bone, eye, scale);
        if (in > worst) {
            worst = in;
            worst_bone = bone;
        }
    }
    zox_tst_xr_eyes_inside += worst > -zox_tst_xr_eyes_near;
    if (worst > zox_tst_xr_eyes_worst) {
        zox_tst_xr_eyes_worst = worst;
        // its part's name (its slot's, BoneSlot)
        const entity slot = zox_valid(worst_bone) ? zox_getv(worst_bone, BoneSlot) : 0;
        const entity part = zox_valid(slot) ? zox_get_link(world, slot, DataLink) : 0;
        snprintf(zox_tst_xr_eyes_part, sizeof(zox_tst_xr_eyes_part), "%s %s", doing,
            zox_valid(part) ? zox_get_name(part) : "?");
    }
}

extern char zox_screenshot_request[256];

// what the eyes see, to tst/xr_eyes/<name>.bmp (both eyes side by side)
void zox_tst_xr_eyes_screenshot(const char* name) {
    char path[128];
    snprintf(path, sizeof(path), "xr_eyes/%s.bmp", name);
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(path));
}

void zox_tst_xr_eyes_check(const char* test) {
    zox_log("[tst] %s: the eyes in the body [%i] frames, the most [%.3f] (%s)", test, zox_tst_xr_eyes_inside,
        zox_tst_xr_eyes_worst, zox_tst_xr_eyes_part);
    zox_tst_check(zox_tst_xr_eyes_inside == 0, "%s: the eyes went into the body [%i] frames, [%.3f] in (%s)", test,
        zox_tst_xr_eyes_inside, zox_tst_xr_eyes_worst, zox_tst_xr_eyes_part);
}
