#include "step.c"
#include "worker.c"
#include "fit.c"

static void zox_systems_wear(ecs* world) {
    zox_system(
        model_wear_system,
        zoxp_update,
        [out] models.ModelRun,
        [none] models.GenerateWear,
        [none] !models.WearAverage,
        [none] ?Prefab,
    );
    zox_system_1(
        wear_fit_spawn_system,
        zoxp_spawn,
        [in] models.WearFit,
        [in] core.Seed,
        [in] colorz.Color,
        [none] ?Prefab,
    );
}
