// Flecs wrapper tests, checking the claims in doc/links.md and doc/children.md
//  - included from src/_/tst/_.c, as "_" is below the tst harness
//  - registered from import_core, as test relations and tags need the world
#include "links.c"
#include "dest.c"
#include "children.c"
#include "map.c"
#include "non_fragment.c"
#include "mass_spawn.c"
#include "mass_delete.c"
#include "prefab_variants.c"
#include "id_reuse.c"
#include "spinlock.c"
#include "wildcard_remove.c"
#include "assume.c"
#include "world_end.c"
#include "id_reused.c"
#include "root_records.c"
#include "link_pages.c"
#include "relied_on.c"
#include "event_costs.c"
#include "up_threads.c"
#include "shared_adds.c"
#include "tag_reads.c"
#include "ways.c"
#include "spawn_ways.c"
#include "delete_ways.c"
#include "change_ways.c"
#include "tag_ways.c"
#include "query_ways.c"
#include "thread_ways.c"
#include "rules.c"
#include "system_all.c"

#include "pipeline_syncs.c"

void zox_tsts_flecs(ecs* world) {
    zox_components_tst_links(world);
    zox_components_tst_dest(world);
    zox_components_tst_children(world);
    zox_components_tst_mass_spawn(world);
    zox_components_tst_prefab_variants(world);
    zox_components_tst_wildcard_remove(world);
    zox_components_tst_assume(world);
    zox_tst_add("links_api", zox_tst_links_api_ready, zox_tst_links_api_check, 30);
    zox_tst_add("dest_cleanup", zox_tst_dest_cleanup_ready, zox_tst_dest_cleanup_check, 10);
    zox_tst_add("children", zox_tst_children_ready, zox_tst_children_check, 30);
    zox_tst_add("map", zox_tst_children_ready, zox_tst_map_check, 10);
    zox_tst_add("nf_cascade", zox_tst_nf_ready, zox_tst_nf_cascade_check, 30);
    zox_tst_add("nf_cascade_deferred", zox_tst_nf_ready, zox_tst_nf_cascade_deferred_check, 30);
    zox_tst_add("nf_mixed_deferred", zox_tst_nf_ready, zox_tst_nf_mixed_deferred_check, 30);
    zox_tst_add("nf_all_deferred", zox_tst_nf_ready, zox_tst_nf_all_deferred_check, 30);
    zox_tst_add("nf_prefabs_deferred", zox_tst_nf_ready, zox_tst_nf_prefabs_deferred_check, 30);
    zox_tst_add("nf_realm", zox_tst_nf_ready, zox_tst_nf_realm_check, 30);
    zox_tst_add("nf_realm_spawn_deferred", zox_tst_nf_ready, zox_tst_nf_realm_spawn_deferred_check, 30);
    zox_tst_add("nf_realm_many", zox_tst_nf_ready, zox_tst_nf_realm_many_check, 30);
    zox_tst_add("nf_realm_full", zox_tst_nf_ready, zox_tst_nf_realm_full_check, 30);
    zox_tst_add("nf_dying_parent", zox_tst_nf_ready, zox_tst_nf_dying_parent_check, 30);
    zox_tst_add("nf_dying_parent_stage", zox_tst_nf_ready, zox_tst_nf_dying_parent_stage_check, 30);
    zox_tst_add("nf_dying_grandparent", zox_tst_nf_ready, zox_tst_nf_dying_grandparent_check, 30);
    zox_tst_add("nf_linked_parent", zox_tst_nf_ready, zox_tst_nf_linked_parent_check, 30);
    zox_tst_add("nf_remove_parent", zox_tst_nf_ready, zox_tst_nf_remove_parent_check, 30);
    zox_tst_add("mass_spawn", zox_tst_mass_spawn_ready, zox_tst_mass_spawn_check, 60);
    zox_tst_set_setup("mass_spawn", NULL, 1);
    zox_tst_add("mass_delete", zox_tst_mass_delete_ready, zox_tst_mass_delete_check, 60);
    zox_tst_set_setup("mass_delete", NULL, 1);
    zox_tst_add("prefab_variants", zox_tst_prefab_variants_ready, zox_tst_prefab_variants_check, 30);
    zox_tst_set_setup("prefab_variants", NULL, 1);
    zox_tst_add("spinlock_threads", zox_tst_instance_id_reuse_ready, zox_tst_spinlock_threads_check, 30);
    zox_tst_set_setup("spinlock_threads", NULL, 1);
    zox_tst_add("instance_id_reuse", zox_tst_instance_id_reuse_ready, zox_tst_instance_id_reuse_check, 30);
    zox_tst_set_setup("instance_id_reuse", NULL, 1);
    zox_tst_add("assume", zox_tst_assume_ready, zox_tst_assume_check, 10);
    zox_tst_set_setup("assume", NULL, 1);
    zox_tst_add("query_world_end", zox_tst_assume_ready, zox_tst_query_world_end_check, 30);
    zox_tst_set_setup("query_world_end", NULL, 1);
    zox_tst_add("parent_id_reused", zox_tst_assume_ready, zox_tst_parent_id_reused_check, 30);
    zox_tst_set_setup("parent_id_reused", NULL, 1);
    zox_tst_add("nf_root_records", zox_tst_assume_ready, zox_tst_nf_root_records_check, 30);
    zox_tst_set_setup("nf_root_records", NULL, 1);
    zox_tst_add("flecs_link_pages", zox_tst_assume_ready, zox_tst_link_pages_check, 10);
    zox_tst_set_setup("flecs_link_pages", NULL, 1);
    zox_tst_add("flecs_wildcard_remove", zox_tst_wildcard_remove_ready, zox_tst_wildcard_remove_check, 30);
    zox_tst_add("flecs_event_costs", zox_tst_event_costs_ready, zox_tst_event_costs_check, 60);
    zox_tst_add("flecs_event_scaling", zox_tst_event_scaling_ready, zox_tst_event_scaling_check, 120);
    zox_tst_set_setup("flecs_wildcard_remove", NULL, 1);
    zox_tst_add("flecs_spawn_ways", zox_tst_spawn_ways_ready, zox_tst_spawn_ways_check, 120);
    zox_tst_set_setup("flecs_spawn_ways", NULL, 1);
    zox_tst_set_perf("flecs_spawn_ways");
    zox_tst_add("flecs_spawn_ways_stress", zox_tst_spawn_ways_ready, zox_tst_spawn_ways_stress_check, 240);
    zox_tst_set_setup("flecs_spawn_ways_stress", NULL, 1);
    zox_tst_set_stress("flecs_spawn_ways_stress");
    zox_tst_add("flecs_delete_ways", zox_tst_delete_ways_ready, zox_tst_delete_ways_check, 120);
    zox_tst_set_setup("flecs_delete_ways", NULL, 1);
    zox_tst_set_perf("flecs_delete_ways");
    zox_tst_add("flecs_delete_ways_stress", zox_tst_delete_ways_ready, zox_tst_delete_ways_stress_check, 240);
    zox_tst_set_setup("flecs_delete_ways_stress", NULL, 1);
    zox_tst_set_stress("flecs_delete_ways_stress");
    zox_tst_add("flecs_change_ways", zox_tst_change_ways_ready, zox_tst_change_ways_check, 120);
    zox_tst_set_setup("flecs_change_ways", NULL, 1);
    zox_tst_set_perf("flecs_change_ways");
    zox_tst_add("flecs_change_ways_stress", zox_tst_change_ways_ready, zox_tst_change_ways_stress_check, 240);
    zox_tst_set_setup("flecs_change_ways_stress", NULL, 1);
    zox_tst_set_stress("flecs_change_ways_stress");
    zox_tst_add("flecs_tag_ways", zox_tst_tag_ways_ready, zox_tst_tag_ways_check, 120);
    zox_tst_set_setup("flecs_tag_ways", NULL, 1);
    zox_tst_set_perf("flecs_tag_ways");
    zox_tst_add("flecs_tag_ways_stress", zox_tst_tag_ways_ready, zox_tst_tag_ways_stress_check, 240);
    zox_tst_set_setup("flecs_tag_ways_stress", NULL, 1);
    zox_tst_set_stress("flecs_tag_ways_stress");
    zox_tst_add("flecs_query_ways", zox_tst_query_ways_ready, zox_tst_query_ways_check, 120);
    zox_tst_set_setup("flecs_query_ways", NULL, 1);
    zox_tst_set_perf("flecs_query_ways");
    zox_tst_add("flecs_query_ways_stress", zox_tst_query_ways_ready, zox_tst_query_ways_stress_check, 240);
    zox_tst_set_setup("flecs_query_ways_stress", NULL, 1);
    zox_tst_set_stress("flecs_query_ways_stress");
    zox_tst_add("flecs_thread_ways", zox_tst_thread_ways_ready, zox_tst_thread_ways_check, 120);
    zox_tst_set_setup("flecs_thread_ways", NULL, 1);
    zox_tst_set_perf("flecs_thread_ways");
    zox_tst_add("flecs_thread_ways_stress", zox_tst_thread_ways_ready, zox_tst_thread_ways_stress_check, 240);
    zox_tst_set_setup("flecs_thread_ways_stress", NULL, 1);
    zox_tst_set_stress("flecs_thread_ways_stress");
    zox_tst_add("flecs_bulk_deferred", zox_tst_rules_ready, zox_tst_bulk_deferred_check, 60);
    zox_tst_set_setup("flecs_bulk_deferred", NULL, 1);
    zox_tst_add("flecs_worker_create", zox_tst_rules_ready, zox_tst_worker_create_check, 60);
    zox_tst_set_setup("flecs_worker_create", NULL, 1);
    zox_tst_add("flecs_bulk_observers", zox_tst_rules_ready, zox_tst_bulk_observers_check, 30);
    zox_tst_set_setup("flecs_bulk_observers", NULL, 1);
    zox_tst_add("flecs_in_place_next", zox_tst_rules_ready, zox_tst_in_place_next_check, 30);
    zox_tst_set_setup("flecs_in_place_next", NULL, 1);
    zox_tst_add_relied_on();
    zox_tsts_up_threads(world);
    zox_tsts_shared_adds(world);
    zox_tsts_tag_reads(world);
    zox_tsts_system_all(world);
    zox_system_immediate(tst_pipeline_mid_system, zoxp_spawn, 0);
    zox_disable(zox_id(tst_pipeline_mid_system));
}
