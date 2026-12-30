// on someone who senses (senses_add), a 2D one's distances in its terrain's tiles
zoxc_float(SightDistance);      // metres they see one in full light, none in their way
zoxc_float(SightCone);          // cos of half the angle they see in, -1 all round
zoxc_float(HearingDistance);    // metres they hear one running, walls or not
// a thing they sensed (prefab_sensed), theirs till they forget it: where it was last sensed is its Position3D (Position2). What it was
//  can be gone since, or never was someone (a scent)
zox_tag(Sensed);
zox_tag(SenserLink);            // whose it is, it goes with them
zox_tag(SensedLink);            // who or what it is, none once that's gone
zox_tag(Sensable);              // on what a 2D one can sense: a character, a thing on the ground (pickups)
zox_tag(Seen);                  // seen now, or a moment ago (sense_hold): added and removed as that changes, for observers
zox_tag(Heard);                 // heard now, the same
zoxc_float(Clarity);            // how clearly, when last sensed: 1 beside them, to 0 as far as they can
// when it was last seen and heard, by its senser's clock: how fresh it is
zoxc_double(SeenAt);
zoxc_double(HeardAt);

void zox_components_senses(ecs* world) {
    zoxd_float(SightDistance);
    zoxd_float(SightCone);
    zoxd_float(HearingDistance);
    zoxd_tag(Sensed);
    zoxd_nf_link_owned(SenserLink);
    zoxd_nf_link(SensedLink);
    zoxd_tag(Sensable);
    zoxd_tag(Seen);
    zoxd_tag(Heard);
    zoxd_float(Clarity);
    zoxd_double(SeenAt);
    zoxd_double(HeardAt);
}
