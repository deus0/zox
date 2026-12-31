zox_tag(Skybox2);
zox_tag(SkyDaylight);
zoxc_float(CloudField);     // on a realm, beside its CloudCentre: half as far as its clouds go across, they wrap past it

static void zox_components_sky2(ecs* world) {
    zoxd_tag(Skybox2);
    zoxd_tag(SkyDaylight);
    zoxd_float(CloudField);
}
