uint debug_ui_raycasted_light(ecs *world, entity raycaster, char *buffer, uint size, uint index) {
    if (!zox_valid(raycaster)) {
        index += snprintf(buffer + index, size - index, "Invalid raycaster\n");
        return index;
    }
    const RaycastVoxelData* data = raycast_of(world, raycaster);
    if (!data) {
        index += snprintf(buffer + index, size - index, "[%s] has no raycast data\n", zox_get_name(raycaster));
        return index;
    }
    index += snprintf(buffer + index, size - index, "Light Debugger\n");
    index += snprintf(buffer + index, size - index, " - Raycast Result [%i]\n", data->result);
    // node debugger
    if (!data->chunk) {
        index += snprintf(buffer + index, size - index, " - No Voxel Node\n");
        return index;
    }
    entity chunk_last = data->chunk_last;
    if (zox_valid(chunk_last)) {
        byte depth_last = zox_getv(chunk_last, RenderDepth);
        const LightOctree* light_node_last = zox_get(chunk_last, LightOctree);
        byte light_last = getv_LightOctree(light_node_last, depth_last, data->positionl_last);
        index += snprintf(buffer + index, size - index, "Last Chunk [%s]\n", zox_get_name(chunk_last));
        index += snprintf(buffer + index, size - index, " - Depth [%i]\n", depth_last);
        index += snprintf(buffer + index, size - index, " - Position [%ix%ix%i]\n", data->positionl_last.x, data->positionl_last.y, data->positionl_last.z);
        index += snprintf(buffer + index, size - index, " - Light Air [%i]\n", light_last);
    } else {
        index += snprintf(buffer + index, size - index, "Chunk Last Invalid\n");
        // return index;
    }
    // data->chunk now chunk_last
    // NOTE: This gets adjacent data from hit voxel!
    if (zox_valid(data->chunk) && zox_has(data->chunk, ChunkNeighbors)) {
        const LightOctree* hit_light_octree = zox_get(data->chunk, LightOctree);
        byte depth_hit = zox_getv(data->chunk, RenderDepth);
        byte face = normal_to_direction(data->normal);
        const ChunkNeighbors* neighbors = zox_get(data->chunk, ChunkNeighbors);
        const LightOctree* neighbor_light_octrees[6];
        fetch_neightbor_light_nodes(world, neighbors, neighbor_light_octrees, zox_light_sky);
        if (!neighbor_light_octrees[0]) {
            entity n = neighbors->value[0];
            zox_loge("Null Neighbor, weirdness: %s", zox_valid(n) ? zox_get_name(n) : "invalid");
            return index;
        }
        // later we can get all lights nearby
        LightOctree adjacent_light = octree_leaf(0);
        const byte is_beside = get_neighbor_LightOctree(hit_light_octree, neighbor_light_octrees, face, data->positionl, depth_hit, &adjacent_light);
        // const LightOctree* adjacent_max_light = get_max_light_on_face_start(hit_light_octree, neighbor_light_octrees, data->positionl, depth_hit, face);
        // byte max_light = adjacent_max_light ? adjacent_max_light->value : 0;
        // Now print
        index += snprintf(buffer + index, size - index, "Hit Chunk [%s]\n", zox_get_name(data->chunk));
        index += snprintf(buffer + index, size - index, " - Depth [%i]\n", depth_hit);
        index += snprintf(buffer + index, size - index, " - Position [%ix%ix%i]\n", data->positionl.x, data->positionl.y, data->positionl.z);
        index += snprintf(buffer + index, size - index, " - Face [%i]\n", face);
        index += snprintf(buffer + index, size - index, " - Light [%i]\n", octree_value(adjacent_light));
        // index += snprintf(buffer + index, size - index, " - Max Light [%i]\n", max_light);
        if (is_beside) {
            // print children
            if (octree_is_open(adjacent_light)) {
                index += snprintf(buffer + index, size - index, " - Adjacent All\n");
                for (byte i = 0; i < 8; i++) {
                    index += snprintf(buffer + index, size - index, "  - Kid Light [%i] [%i]\n", i, octree_value(octree_child(adjacent_light, i)));
                }
                index += snprintf(buffer + index, size - index, " - Adjacent Only\n");
                // the four against the hit voxel: on its side of theirs
                for (byte i = 0; i < 8; i++) {
                    if (((i >> (face / 2)) & 1) != (face & 1)) {
                        index += snprintf(buffer + index, size - index, "  - Kid Light [%i] [%i]\n", i, octree_value(octree_child(adjacent_light, i)));
                    }
                }
            }
        }
    }

    return index;
}