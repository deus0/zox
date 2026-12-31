// Octree Types
//  - every octree type is another name for octree_node (typedef octree_node T, before it) and uses the same functions (typed.c): zoxc_octree(T, default_value)
//  - zoxd_octree(T) registers it with its hooks

// NOTE: flecs copy/move assign into a constructed dst, which may hold a tree, so free it first
#define zoxc_octree(T, default_value)\
zoxc_custom(T);\
zox_octree_functions(T, default_value)\
\
zox_ctor(T, ptr, {\
    create_##T(ptr);\
})\
\
zox_copy(T, dst, src, {\
    collapse_##T(dst);\
    clone_##T(dst, src);\
})\
\
zox_move(T, dst, src, {\
    collapse_##T(dst);\
    move_##T(dst, src);\
})\
\
zox_dtor(T, ptr, {\
    collapse_##T(ptr);\
})

#define zoxd_octree(T)\
    zoxd(T);\
    zox_define_hooks(T)
