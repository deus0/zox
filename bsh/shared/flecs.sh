# flecs' build flags, the same for every platform: flecs.c and what includes flecs.h have to agree on them
#  - ids under the first are looked up in an array of each table's, 2 bytes an id, those over it in a hash map. Zoxel
#    has over 1800 components and tags (doc/flecs/speed.md). A power of 2
#  - the second is the same for the component records, one array in the world
flecs_flags="-DFLECS_HI_COMPONENT_ID=2048 -DFLECS_HI_ID_RECORD_ID=4096"
