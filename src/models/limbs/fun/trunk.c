// where a grown model's first limb (a tree's trunk) stands, in blocks, its cube cube of them a side: the block its middle
//  goes through h blocks up from its foot's, off it; 0 from where the first limb forks off it on (not its roots)
//  - what's solid of it (vegetation/sys/chunks.c puts a block there); every limb's way and thickness is in ModelLimbs
static inline byte limbs_trunk_block(const ModelLimbs* limbs, int length, byte cube, int h, int3* offset) {
    const float block = (float) length / cube, middle = (h + 0.5f) * block;
    if (!limbs->length) {
        return 0;
    }
    const entity trunk = limbs->value[0].pin;
    for (int i = 0; i < limbs->length && h; i++) {
        const ModelLimb* limb = &limbs->value[i];
        if (limb->pin != trunk && !limb->place && limbs->value[limb->parent].pin == trunk &&
            limb->from.y >= block && limb->from.y < middle)
        {
            return 0;
        }
    }
    for (int i = 0; i < limbs->length && limbs->value[i].pin == trunk; i++) {
        const ModelLimb* limb = &limbs->value[i];
        if (limb->to.y > middle) {
            const float t = clampf((middle - limb->from.y) / fmaxf(limb->to.y - limb->from.y, 0.01f), 0, 1);
            const float3 at = float3_sub(float3_lerp(limb->from, limb->to, t), limbs->value[0].from);
            *offset = (int3) { (int) roundf(at.x / block), h, (int) roundf(at.z / block) };
            return 1;
        }
    }
    return 0;
}
