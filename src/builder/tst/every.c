// tst: builder_every, a graph with every kind of node in it: none goes wrong, and those no other test has do what they say
//  - align: a sign on a wall's face, looking out of it; a see through material; a material on a whole mesh, on a section of one; a texture on a mesh
//  - run: bash bsh/tst.sh builder_every --module builder
static const char builder_tst_every[] =
    "build every\n"
    "texture stone from=tst_stone size=32\n"
    "material rough texture=stone\n"
    "material properties bright of=rough color=250,200,100 brightness=1.5 glow=0.2\n"
    "material glass color=90,160,220 alpha=0.4\n"
    "place there at=0,0,3 turn=0,90,0 scale=1,2,1\n"
    "place further by=there at=2,0,0\n"
    "box wall size=4,3,0.2\n"
    "plane floor size=4,4 cells=2,2\n"
    "cylinder column sides=12\n"
    "stairs up steps=3\n"
    "prism roof\n"
    "ramp way\n"
    "arch vault\n"
    "pipe duct\n"
    "polygon plan points=0,0,3,0,3,3,1,1 height=2\n"
    "face own points=0,0,0,1,0,0,1,1,0\n"
    "face of=own points=0,0,0,1,1,0,0,1,0\n"
    "mesh cube from=cube\n"
    "value wide=0.4 half=$wide/2\n"
    "revolve cup points=0,0,$half,0,$wide,1 sides=8\n"
    "ball round size=$wide,$wide,1-$wide sides=8\n"
    "tube cord points=0,0,0,1,0,0,1,1,0 thick=0.1 steps=3\n"
    "box soft size=1,1,1 bevel=0.1\n"
    "repeat of=soft count=3 at=2,0,0\n"
    "extrude taller of=wall faces=top distance=0.5 along=0,1,0\n"
    "inset of=taller faces=south amount=0.2\n"
    "subdivide of=floor times=1\n"
    "slice of=taller faces=sides at=0,1,0 along=0,1,0\n"
    "cut of=taller size=1,2,1 turn=0,10,0\n"
    "transform moved of=column by=there\n"
    "box sign size=1,0.1,0.5\n"
    "align of=sign onto=wall faces=south at=0,0,0\n"
    "align tilted of=column to=1,0,0\n"
    "mirror of=way axis=z at=0.5\n"
    "flip of=duct\n"
    "delete of=roof faces=bottom\n"
    "roughen of=floor amount=0.05 seed=4 chance=0.5 roll=3\n"
    "number thick is=0.1\n"
    "add half_more a=thick b=0.5\n"
    "vector big x=half_more y=1 z=1\n"
    "box lump size=big\n"
    "sweep mould points=0,0,0.2,0,0,0.2 path=0,0,0,0,0,2,2,0,2 twist=20 end=0.5\n"
    "sweep shell points=-1,0,1,0,1,1,-1,1 to=-1,0,1,0,0.5,1,-0.5,1 path=0,0,0,0,0,1,0,0,2 sizes=0.5,0.5,1,1,0.8,0.8 round=0.1 steps=2\n"
    "tube elbow points=0,0,0,0,1,0,1,1,0 thick=0.1 bend=0.3\n"
    "ring collar points=1,0,1.2,0,1.2,0.2,1,0.2 from=10 turn=90 sides=6 round=0.05\n"
    "coil spring size=0.4,1,0.4 turns=5 thick=0.04\n"
    "plane leaf size=2,2 cells=2,2\n"
    "thicken of=leaf amount=0.1\n"
    "vector slim x=thick y=1 z=0.1\n"
    "box post size=slim\n"
    "follow posts of=post path=0,0,0,4,0,0 count=3 upright=yes\n"
    "twist lumps of=lump turn=30\n"
    "taper of=lumps to=0.5\n"
    "bend of=lumps turn=20 toward=z\n"
    "bulge of=lumps amount=0.1\n"
    "carve carved of=lump with=round\n"
    "overlap shared of=lump with=round\n"
    "unite united of=lump with=round\n"
    "bevel of=lump amount=0.05\n"
    "smooth of=lump times=1\n"
    "scatter strewn of=post onto=floor count=4 seed=2 scale=0.5,1 up=world\n"
    "jitter of=strewn move=0.1,0,0.1 turn=0,10,0 size=0.1\n"
    "paint of=mould color=200,100,50 to=20,20,20\n"
    "vary of=posts amount=0.3 every=2\n"
    "part other file=part size=1,2,1\n"
    "graph file=part size=1,1,2\n"
    "combine shapes of=column,up,roof,way,vault,duct,plan,own,cube,cup,round,cord,soft,moved,tilted,mould,posts,lumps,carved,shared,united,lump,strewn,other,shell,elbow,collar,spring,leaf\n"
    "join both of=wall,sign\n"
    "recalculate normals of=shapes angle=30\n"
    "set normals of=floor to=0,1,0\n"
    "cut of=wall at=1.5,1,0 size=0.6,0.6,1 shape=round\n"
    "bake light of=taller size=1 reach=1 ground=no\n"
    "uv mapping of=shapes as=round size=0.5\n"
    "set uv of=floor uvs=0,0,1,0,1,1,0,1\n"
    "texture transform of=taller scale=2,2 turn=45 offset=0.5,0\n"
    "apply material of=both material=glass\n"
    "apply material of=shapes faces=top material=bright\n"
    "apply texture of=floor texture=stone as=face\n"
    "generate mesh pane of=both\n"
    "generate mesh things of=shapes\n"
    "generate mesh ground of=floor\n"
    "generate mesh plain of=taller\n"
    "apply material painted of=plain material=glass section=0\n"
    "apply texture papered of=plain texture=stone\n"
    "origin at=0,0,10\n"
    "spawn mesh a of=pane\n"
    "spawn mesh b of=things by=further\n"
    "spawn mesh c of=ground solid=no\n"
    "spawn mesh d of=painted\n"
    "spawn mesh sheet of=papered\n"
    "instance mesh e of=b at=0,5,0\n"
    "array f of=pane count=2,1,1 spacing=5,0,0\n"
    "set transform of=e at=0,6,0 turn=0,45,0\n"
    "parent of=e to=f keep=no\n";
static entity builder_tst_every_build;
static int builder_tst_every_frames;

static byte builder_every_ready(ecs* world) {
    if (!builder_tst_every_frames++) {
        const byte texture = builder_tst_file(world, "stone.graph", "texture tst_stone size=16 tile=1\nfill color=120,120,120\nvary amount=9\n");
        const byte part = builder_tst_file(world, "part.graph", "build tst_part\nbox crate\ngenerate mesh crates of=crate\nspawn mesh of=crates at=0,0,1\n");
        zox_tst_check(texture && part && builder_tst_file(world, "every.graph", builder_tst_every), "a file isn't read");
        builder_tst_every_build = spawn_build(world, 0, "every", float3_zero, quaternion_identity);
        return 0;
    }
    entity_array_d* waits = zox_each_collect(world, zox_id(BuilderTextureWaits));
    const byte drawn = !waits->size;
    dispose_entity_array_d(waits);
    zox_tst_waiting = "the build of every node and its textures";
    return zox_has(builder_tst_every_build, BuilderDone) && builder_tst_every_frames > 5 && drawn;
}

// a piece of a build by its label
static entity builder_tst_piece(ecs* world, entity build, const char* label) {
    entity pieces[16];
    const int count = zox_get_children_by_id(world, build, pieces, 16, zox_id(BuilderPiece));
    for (int i = 0; i < count; i++) {
        const char* name = zox_get(pieces[i], ZoxName)->value;
        const size_t length = strlen(name), end = strlen(label);
        if (length >= end && !strcmp(name + length - end, label)) {
            return pieces[i];
        }
    }
    return 0;
}

static entity builder_tst_section(ecs* world, entity piece, int most) {
    entity sections[8] = { 0 };
    const int count = zox_get_children_by_id(world, piece, sections, 8, zox_id(BuilderSection));
    zox_tst_check(count == most, "[%s] has [%i] sections, not [%i]", zox_get(piece, ZoxName)->value, count, most);
    return sections[0];
}

static void builder_every_check(ecs* world) {
    const entity graph = builder_graph_find(world, "every");
    entity_array_d* kinds = zox_each_collect(world, zox_id(BuilderKind));
    for (size_t i = 0; i < kinds->size; i++) {
        if (zox_get(kinds->data[i], BuilderKind)->step == builder_group_step) {
            continue;       // another module's, its own tests have it
        }
        zox_tst_check(node_graph_has(world, graph, kinds->data[i]), "[%s] isn't in it", zox_get_name(kinds->data[i]));
    }
    dispose_entity_array_d(kinds);
    int errors = 0;
    const entity again = builder_tst_build(world, graph, float3_zero, &errors);
    zox_tst_check(!errors, "[%i] of its nodes went wrong", errors);
    zox_delete(again);
    const entity a = builder_tst_piece(world, builder_tst_every_build, " a"), b = builder_tst_piece(world, builder_tst_every_build, " b"),
        d = builder_tst_piece(world, builder_tst_every_build, " d"), papered = builder_tst_piece(world, builder_tst_every_build, " sheet"),
        f = builder_tst_piece(world, builder_tst_every_build, " f");
    zox_tst_check(a && b && d && papered && f, "a piece isn't there");
    if (!a || !b || !d || !papered || !f) {
        return;
    }
    zox_tst_check(fabsf(zox_getv(a, Position3D).z - 10) < 0.01f, "the origin isn't where it's from");
    const entity pane = builder_tst_section(world, a, 1);
    zox_tst_check(zox_has(pane, TransparentMesh), "glass isn't see through");
    // the sign lies on the wall's south, its top looking south: nothing of it is north of the wall
    const MeshVertices* vertices = zox_get(pane, MeshVertices);
    float south = 0;
    for (int i = 0; i < vertices->length; i++) {
        south = float_min(south, vertices->value[i].z);
    }
    zox_tst_check(fabsf(south + 0.2f) < 0.01f, "a sign 0.1 thick on a wall reaches [%f] south, not 0.2", -south);
    // 10 the origin, 3 there, and 2 along its x, which looks south turned 90
    const float3 further = zox_getv(b, LocalPosition3D);
    zox_tst_check(fabsf(further.y) < 0.01f && fabsf(further.z - 11) < 0.01f, "a place in a place is [%f %f %f]", further.x, further.y, further.z);
    zox_tst_check(zox_has(builder_tst_section(world, d, 1), TransparentMesh), "a mesh's section isn't of its material");
    zox_tst_check(zox_has(builder_tst_section(world, papered, 1), TextureData), "a mesh has no texture");
    const entity in = builder_tst_piece(world, f, " e");
    zox_tst_check(in && zox_getv(in, LocalPosition3D).y == 6, "what's parented isn't where it's set, in its parent");
    zox_delete(builder_tst_every_build);
}
