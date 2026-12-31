// groups: which muscle, fat or bone is thickest under a place of a skin, by the group each strand's and pad's line says it's of. A mask of a body:
//  worked out where it's asked for, kept by nothing

// two of each on a model that shows them: its own, and darker where it meets the next
static const color_rgb flesh_group_colors[group_end] = {
    [group_none] = { 150, 150, 154 }, [group_face] = { 176, 130, 206 }, [group_neck] = { 92, 170, 196 }, [group_chest] = { 226, 122, 158 },
    [group_bust] = { 206, 150, 220 }, [group_shoulder] = { 70, 122, 200 }, [group_arm_front] = { 88, 196, 170 }, [group_arm_back] = { 120, 96, 190 },
    [group_forearm] = { 196, 108, 190 }, [group_hand] = { 230, 120, 170 }, [group_back] = { 78, 150, 120 }, [group_side] = { 226, 172, 92 },
    [group_belly] = { 96, 206, 150 }, [group_seat] = { 222, 124, 98 }, [group_hip] = { 206, 84, 124 }, [group_thigh_front] = { 84, 190, 186 },
    [group_thigh_inner] = { 156, 104, 204 }, [group_thigh_back] = { 74, 112, 178 }, [group_calf_front] = { 122, 190, 104 }, [group_calf_back] = { 214, 154, 84 },
    [group_foot] = { 224, 116, 176 }
};

#define group_round 0.09f         // how far round a place it's asked too, in heads: the most of them is its group, so one has no islands in it
#define group_seam 0.36f          // where two meet: another has that share of them
#define group_pad 0.022f          // a pad's that thick, in heads, before it's what is seen

// a bone with no strand of a group by it
static byte group_of_part(byte part) {
    return part == body_head ? group_face : part == body_neck ? group_neck : part == body_hand ? group_hand : part == body_foot ? group_foot : group_none;
}

// added to a model's colours, after its own: the first of them is group_none's
static void group_colors_add(ColorRGBs* colors) {
    for (byte i = 0; i < group_end; i++) {
        const color_rgb c = flesh_group_colors[i];
        add_to_ColorRGBs(colors, c);
        add_to_ColorRGBs(colors, ((color_rgb) { c.r * 0.62f, c.g * 0.62f, c.b * 0.62f }));
    }
}

// the group at one place on a bone, of the strands and pads near
static byte group_at(const ModelStrands* strands, const int* nearby, int count, const PadNear* pads, const ModelLimbs* limbs, float3 p, int bone, float head) {
    float away[group_end];
    for (byte i = 0; i < group_end; i++) {
        away[i] = 1e6f;
    }
    const byte part = limbs->value[bone].part, own = group_of_part(part);
    if (own && part != body_neck) {
        return own;
    }
    for (int i = 0; i < count; i++) {
        const ModelStrand* s = &strands->value[nearby[i]];
        if (s->group) {
            away[s->group] = fminf(away[s->group], strand_distance(s, p));
        }
    }
    byte first = own;
    for (byte i = 1; i < group_end; i++) {
        first = away[i] < away[first] ? i : first;
    }
    for (int i = 0; i < pads->count; i++) {
        const ModelPad* pad = &pads->pads->value[pads->nearby[i]];
        const float thick = pad->group && pad_reaches(limbs, pad->bone, bone) ? pad_thick(pad, p) : 0;
        if (thick > group_pad * head) {
            return pad->group;
        }
    }
    return first;
}

// the group of p, what most of the places round it are of; *seam: it's where two meet
static byte flesh_group(const ModelStrands* strands, const int* nearby, int count, const PadNear* pads, const ModelLimbs* limbs, float3 p, int bone, float head, byte* seam) {
    byte votes[group_end] = { 0 }, all = 0;
    for (sbyte x = -1; x <= 1; x++) for (sbyte y = -1; y <= 1; y++) for (sbyte z = -1; z <= 1; z++) {
        const float away = sqrtf(int_max(1, x * x + y * y + z * z));
        const float3 at = float3_add(p, float3_scale((float3) { x, y, z }, group_round * head / away));
        votes[group_at(strands, nearby, count, pads, limbs, at, bone, head)]++;
        all++;
    }
    byte first = 0, next = 0;
    for (byte i = 0; i < group_end; i++) {
        if (votes[i] > votes[first]) {
            next = first;
            first = i;
        } else if (i != first && (votes[i] > votes[next] || next == first)) {
            next = i;
        }
    }
    *seam = next != first && votes[next] > group_seam * all;
    return first;
}
