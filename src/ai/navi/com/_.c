// a node's heat, how good it is to walk there: 0 where nobody can stand, the more the better
//  - an air voxel up to navi_drop - 1 over its ground has the ground's too: it's where one there comes down
#define navi_none 0
#define navi_cold 32        // water, a ledge over a drop, by a fire
#define navi_mild 64        // open ground
#define navi_warm 160       // where people live, less by the distance to it
#define navi_hot 224        // roads, doorways
#define navi_unknown 255    // not worked out: nothing's said of it

typedef struct {
    void* ptr;
    ushort value;
} NaviOctree;

zoxc_octree_basic(NaviOctree, navi_unknown);
zoxc_dirty(NaviOctree);     // its voxels changed, or those round it
zoxc_system_dirty(NaviOctree);
zoxc_dirty(NaviBuilt);      // its heat was worked out anew: what's made from it is made again
zoxc_system_dirty(NaviBuilt);

void zox_components_navi(ecs* world) {
    zoxd_octree(NaviOctree);
    zoxd_dirty(NaviOctree);
    zoxd_dirty(NaviBuilt);
}
