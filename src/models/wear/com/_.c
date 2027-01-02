zox_tag(ModelWearNode);         // cloth grown out of a body's own voxels: what of it, how far out (ins/node.c)
zox_tag(ModelPartNode);         // a mark on it by a part of the body: a button line, a pocket, an open front, a collar
zox_tag(ModelEdgeNode);         // a mark along where it ends on a part: a hem, a cuff
zox_tag(ModelHangNode);         // what of it hangs loose under the hips, in pieces that swing
zox_tag(WearModel);             // a cloth's model, made round a body: its item's, the average one's; others in its group (fun/find.c)
zox_tag(GenerateWear);          // a model's wear step is a worker's (sys/worker.c), its run waits
zox_tag(WearAverage);           // it has no body to be made round: the average one, its lists to make (parts/sys/wear_average.c)
typedef struct {
    entity body;                // the vox of a body that has its parts listed
} WearFit;                      // a cloth's model: a body wants one made round it (sys/fit.c). One at a time, the last to ask: two
                                //  alike get one. On the model and not the body, as it's the cloth's work
zoxc_custom(WearFit);
#include "hang.c"
zox_tag(PinWearChest);
zox_tag(PinWearHips);
zox_tag(PinWearArms);
zox_tag(PinWearLegs);
zox_tag(PinWearLoose);
zox_tag(PinWearFall);
zox_tag(PinWearStiff);
zox_tag(PinWearFolds);
zox_tag(PinWearFlare);
zox_tag(PinWearShade);
zox_tag(PinWearJoined);
zox_tag(PinWearWeave);
zox_tag(PinWearThread);
zox_tag(PinWearPart);
zox_tag(PinWearFrom);
zox_tag(PinWearTo);
zox_tag(PinWearTaper);
zox_tag(PinWearFill);
zox_tag(PinWearEnd);
zox_tag(PinWearTall);
zox_tag(PinWearHold);
zox_tag(PinWearStitch);
zox_tag(PinWearPieces);
zox_tag(PinWearBones);

static void zox_components_wear(ecs* world) {
    zoxd_tag(ModelWearNode);
    zoxd_tag(ModelPartNode);
    zoxd_tag(ModelEdgeNode);
    zoxd_tag(ModelHangNode);
    zoxd_tag(WearModel);
    zoxd_tag(GenerateWear);
    zoxd_tag(WearAverage);
    zoxd(WearFit);
    zoxd_arrayd(WearHangs);
    zoxd_tag(PinWearChest);
    zoxd_tag(PinWearHips);
    zoxd_tag(PinWearArms);
    zoxd_tag(PinWearLegs);
    zoxd_tag(PinWearLoose);
    zoxd_tag(PinWearFall);
    zoxd_tag(PinWearStiff);
    zoxd_tag(PinWearFolds);
    zoxd_tag(PinWearFlare);
    zoxd_tag(PinWearShade);
    zoxd_tag(PinWearJoined);
    zoxd_tag(PinWearWeave);
    zoxd_tag(PinWearThread);
    zoxd_tag(PinWearPart);
    zoxd_tag(PinWearFrom);
    zoxd_tag(PinWearTo);
    zoxd_tag(PinWearTaper);
    zoxd_tag(PinWearFill);
    zoxd_tag(PinWearEnd);
    zoxd_tag(PinWearTall);
    zoxd_tag(PinWearHold);
    zoxd_tag(PinWearStitch);
    zoxd_tag(PinWearPieces);
    zoxd_tag(PinWearBones);
}
