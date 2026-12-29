#define brain_field_wait 6      // frames a number stays, to be read

// a neuron's card is as bright as it's loud, its edge white while it's the action picked
void brain_glow_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    zox_sys_out(FillColor);
    zox_sys_out(OutlineColor);
    for (int i = 0; i < it->count; i++) {
        const entity e = Target_[i].value;
        FillColor_[i].value = brain_neuron_color(world, e);
        OutlineColor_[i].value = brain_acts(world, e) ? brain_color_picked : brain_color_edge;
    }
    zox_sys_on_end();
} zoxd_system(brain_glow_system);

void brain_picture_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    zox_sys_out(TextureData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (brain_picture_draw(world, Target_[i].value, &TextureData_[i])) {
            zox_add(e, TextureDirty);
        }
    }
    zox_sys_on_end();
} zoxd_system(brain_picture_system);

void brain_footing_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    zox_sys_in(TextureSize);
    zox_sys_out(TextureData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (brain_footing_draw(world, Target_[i].value, &TextureData_[i], TextureSize_[i].value)) {
            zox_add(e, TextureDirty);
        }
    }
    zox_sys_on_end();
} zoxd_system(brain_footing_system);

void brain_wire_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(BrainWire);
    zox_sys_out(Color);
    zox_sys_out(LineThickness);
    for (int i = 0; i < it->count; i++) {
        const brain_wire* wire = &BrainWire_[i].value;
        const brain_wire_now now = brain_wire_live(world, wire);
        Color_[i].value = brain_wire_color(wire, now);
        LineThickness_[i].value = brain_wire_thickness(now.weight);
    }
    zox_sys_on_end();
} zoxd_system(brain_wire_system);

// but the one that's typed in
void brain_field_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    zox_sys_in(BrainField);
    zox_sys_out(TextData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!zox_sys_turn(e, brain_field_wait) || zox_get_parent(world, e) == input_field_focus) {
            continue;
        }
        char text[32];
        brain_field_text(world, Target_[i].value, BrainField_[i].value, text, sizeof(text));
        if (set_text_component(&TextData_[i], text)) {
            zox_add(e, Refresh);
        }
    }
    zox_sys_on_end();
} zoxd_system(brain_field_system);

// the window keeps the last reward, and is drawn again once the brain's neurons or links are others
void brain_window_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Target);
    zox_sys_in(BrainDrawn);
    zox_sys_out(BrainRewardSeen);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity brain = Target_[i].value;
        if (!zox_alive(brain)) {
            continue;
        }
        const float reward = brain_rewarded(world, brain);
        BrainRewardSeen_[i].value = reward ? reward : BrainRewardSeen_[i].value;
        if (brain_shape(world, brain) != BrainDrawn_[i].value && !zox_has(e, BrainRedraw)) {
            zox_add(e, BrainRedraw);
        }
    }
    zox_sys_on_end();
} zoxd_system(brain_window_system);
