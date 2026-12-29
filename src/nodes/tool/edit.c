// The command line's edits of a graph (nodegraph --set, --bind): a node's property or a variable, its value as text (io/values.c)

byte nodegraph_tool_set_property(ecs* world, entity graph, char* edit, const NodegraphProperty* list, int count, byte2 (*byte_range)(entity)) {
    char* selector = strchr(edit, ':');
    char* property = selector ? strchr(selector + 1, ':') : NULL;
    char* value = property ? strchr(property + 1, '=') : NULL;
    if (!value) return 0;
    *selector++ = *property++ = *value++ = 0;
    entity target = 0;
    if (!strcmp(edit, "node")) {
        char* end;
        long step = strtol(selector, &end, 10);
        if (*end || step < 1 || step > node_stack_max) return 0;
        target = zox_get_link(world, graph, NodeLink);
        while (--step && target) target = zox_get_link(world, target, NodeLink);
    } else if (!strcmp(edit, "var")) {
        target = find_node_variable(world, graph, selector);
    }
    if (!target) return 0;

    for (int i = 0; i < count; i++) {
        const NodegraphProperty field = list[i];
        if (strcmp(field.name, property) || !zox_has_id(target, field.component)) continue;
        return nodegraph_set_property_value(world, target, field, value, byte_range) != 0;
    }
    return 0;
}

byte nodegraph_tool_edits(ecs* world, NodegraphToolRun* run, byte (*set)(ecs*, entity, char*), byte (*bind)(ecs*, entity, char*)) {
    FILE* request = fopen(run->request, "r");
    if (!request) return 0;
    char line[8192];
    for (int i = 0; i < 8; i++) {
        if (!nodegraph_tool_line(request, line, sizeof(line))) {
            fclose(request);
            return 0;
        }
    }
    while (fgets(line, sizeof(line), request)) {
        char* newline = strchr(line, '\n');
        if (!newline) {
            fclose(request);
            return 0;
        }
        *newline = 0;
        char edit[sizeof(line)];
        memcpy(edit, line, (size_t) (newline - line) + 1);
        byte ok;
        if (!strncmp(line, "set ", 4)) {
            ok = set && set(world, run->graph, edit + 4);
        } else if (!strncmp(line, "bind ", 5)) {
            ok = bind && bind(world, run->graph, edit + 5);
        } else {
            ok = 0;
        }
        if (!ok) {
            zox_loge("[nodegraph] invalid edit or binding [%s]", line);
            fclose(request);
            return 0;
        }
    }
    const byte read = !ferror(request);
    return fclose(request) == 0 && read;
}
