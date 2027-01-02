#include "slot_layout.c"
#include "slot_definitions.c"
#include "slot_tooltip.c"
#include "body_height.c"
#include "box_body.c"
#include "head_own.c"
#include "body_character_res.c"
#include "genes_walk.c"
#include "body_genome.c"
#include "feet_removed.c"
#include "body_set.c"
#include "body_full.c"
#include "body_builds.c"
#include "slot_types.c"
#include "menu_tabs.c"
#include "clothes.c"
#include "body_views.c"
#include "joint_poses.c"
#include "hand_poses.c"
#include "arm_length.c"
#include "ik_poses.c"
#include "punch_views.c"
#include "walk_views.c"
#include "handling_views.c"
#include "outline_views.c"
#include "gear_stats.c"
#include "gear_slots.c"
#include "kind_wears.c"
#include "spare_clothes.c"
#include "restored_equips.c"

void zox_tsts_parts(ecs* world) {
    zox_tsts_parts_slot_layout(world);
    zox_tsts_part_slot_definitions(world);
    zox_tsts_slot_tooltip(world);
    zox_tsts_body_height(world);
    zox_tst_add("feet_removed", zox_tst_feet_removed_ready, zox_tst_feet_removed_check, 60);
    zox_tst_set_setup("feet_removed", NULL, 1);
    zox_tsts_body_builds(world);
    zox_tsts_joint_poses(world);
    zox_tst_add("body_set", zox_tst_body_set_ready, zox_tst_body_set_check, 60);
    zox_tst_set_setup("body_set", NULL, 1);
    zox_tst_add("body_full", zox_tst_assume_ready, zox_tst_body_full_check, 10);
#ifndef zox_module_universe
    zox_tst_add("body_character_res", zox_tst_body_character_res_ready, zox_tst_body_character_res_check, 60);
    zox_tst_set_setup("body_character_res", NULL, 1);
    zox_tst_set_manual("body_character_res");
    zox_tst_add("genes_walk", zox_tst_genes_walk_ready, zox_tst_genes_walk_check, 60);
    zox_tst_set_manual("genes_walk");
    zox_tst_add("body_genome", zox_tst_assume_ready, body_genome_check, 10);
    zox_tst_set_manual("body_genome");
    zox_tst_set_setup("genes_walk", NULL, 1);
    zox_tst_add("head_own", zox_tst_head_own_ready, zox_tst_head_own_check, 20);
    zox_tst_set_manual("head_own");
#endif
    zox_tsts_equipment_slot_types(world);
    zox_tsts_parts_tabs(world);
    zox_tsts_gear_stats(world);
    zox_tsts_gear_slots(world);
    zox_tsts_kind_wears(world);
    zox_tsts_spare_clothes(world);
    zox_tsts_restored_equips(world);
#ifndef zox_module_universe
    zox_tsts_body_views(world);
    zox_tsts_hand_poses(world);
    zox_tsts_arm_length(world);
    zox_tsts_ik_poses(world);
    zox_tsts_punch_views(world);
    zox_tsts_walk_views(world);
    zox_tsts_handling_views(world);
    zox_tsts_outline_views(world);
#endif
}
