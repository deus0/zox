// on a node kind's tag: what it does. What it takes and makes is its pins (NodeLine, io/lines.c)
//  - a name is for who reads it: the pin's linked to what it names (ValueLink) as its graph gets ready (fun/ready.c), and a step goes by the link
typedef struct {
    void (*step)(const builder_step*);
    entity (*find)(ecs*, const char* name);     // what its PinCalled names, NULL it has none
} BuilderKind;
zoxc_custom(BuilderKind);
