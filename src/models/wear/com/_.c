zox_tag(ModelWearNode);         // cloth grown out of a body's own voxels: what of it, how far out (ins/node.c)
zox_tag(ModelPartNode);         // where a part of the body it's worn on is: a box out of its "shape", for the nodes after
zox_tag(WearModel);             // a cloth's model, made round a body: its item's, the average one's; others in its group (fun/find.c)
zox_tag(GenerateWear);          // a model's wear step is a worker's (sys/worker.c), its run waits
zox_tag(WearAverage);           // it has no body to be made round: the average one, its lists to make (parts/sys/wear_average.c)
typedef struct {
    entity body;                // the vox of a body that has its parts listed
} WearFit;                      // a cloth's model: a body wants one made round it (sys/fit.c). One at a time, the last to ask: two
                                //  alike get one. On the model and not the body, as it's the cloth's work
zoxc_custom(WearFit);
zox_tag(PinWearChest);
zox_tag(PinWearHips);
zox_tag(PinWearArms);
zox_tag(PinWearLegs);
zox_tag(PinWearLoose);
zox_tag(PinWearFall);
zox_tag(PinWearJoined);
zox_tag(PinWearPart);
zox_tag(PinWearFrom);
zox_tag(PinWearTo);

static void zox_components_wear(ecs* world) {
    zoxd_tag(ModelWearNode);
    zoxd_tag(ModelPartNode);
    zoxd_tag(WearModel);
    zoxd_tag(GenerateWear);
    zoxd_tag(WearAverage);
    zoxd(WearFit);
    zoxd_tag(PinWearChest);
    zoxd_tag(PinWearHips);
    zoxd_tag(PinWearArms);
    zoxd_tag(PinWearLegs);
    zoxd_tag(PinWearLoose);
    zoxd_tag(PinWearFall);
    zoxd_tag(PinWearJoined);
    zoxd_tag(PinWearPart);
    zoxd_tag(PinWearFrom);
    zoxd_tag(PinWearTo);
}
