zox_tag(Shared);            // on a definition: its value goes to who has the thing
zox_tag(SharedAll);         // beside it: who has this goes to everyone, near or not
zox_tag(SharedOften);       // beside it, on Position3D or Rotation3D: a thing's own goes in small packets as it moves (fun/moves.c)
zox_tag(OwnerOnly);         // on a definition that isn't Shared: only who runs a thing has it, a copy is made without (fun/share.c)
zox_tag(SharedKind);        // on a prefab: a peer may have things made from it, or from what's in it or made of it (share_kind)
zox_tag(SharedSource);      // a member's link to the prefab's child it was made from, on that child to itself
zox_tag(ShareApart);        // on a member: each machine makes its own, nothing of it is told
zox_tag(SharedRoot);        // on a thing: it's shared, with all under it that holds a shared value (share)
zox_tag(OwnerLink);         // a copy's link to the peer it came from, whose word it goes by. It goes with it. None on what's run here
zox_tag(RunElsewhere);      // on a realm: another machine runs what lives in it, here are its copies (a client's game)
zox_tag(ShareTaken);        // a thing that was another machine's copy: that one's gone, it's run here from now (share_take_all)
zox_tag(SharedWatched);     // a definition's changes are noted
zox_tag(ShareIdentify);     // waits for its ID, and those under it (sys/identify.c)
zox_tag(ShareDirty);        // a thing with something noted
zox_tag(ShareUpdate);       // a frame after: the peers read it (sys/_.c)
zox_tag(ShareAsked);        // a thing somebody was told whole: how it moves is said at the next chance
zox_tag(ShareMoved);        // one whose move is to be said: the peers read ShareOften, nobody writes it till that's done
zox_tag(ShareHearing);      // a peer with something in
zox_tag(ShareBroken);       // a peer that said what can't be read: nothing more of it is
zox_tag(ShareApplying);     // on Shared, while copies are changed by what came

typedef struct {
    trees_notes notes;      // what changed, as it does
    trees_notes telling;    // what the peers read, while it's ShareUpdate
    byte known;             // it and its members have their IDs, one that comes is given its own: its changes are noted from then on
} share_notes;
zoxc_dest(ShareNotes, share_notes*);

// how a thing goes, as a small packet says it: from a place on by a velocity along the ground
typedef struct {
    float3 place;
    float3 velocity;
    float facing;           // radians about up, from +z to +x. Without share_has_facing it's the way it goes
    byte has;               // what's said of it, share_has_*
} share_move;

typedef struct {
    share_move told;        // the last that was said, as it's read there: where a copy is by now is worked out from it
    double when;
    int tick;
    float3 last;            // where it was a tick ago
    byte still;             // how many ticks it hasn't moved for
    byte moving;            // something was said since it last came to rest
} share_often;
zoxc(ShareOften, share_often);          // on what's SharedOften, a copy too: it's told on

typedef struct {
    share_move told;
    double when;
    float4 rotation;        // at rest: exactly
    byte rest;              // it came by the journal: it stays there, and ends exactly there
} share_steer;
zoxc(SteerTo, share_steer);             // a copy goes to where its owner's is (sys/steer.c)
zox_tag(WalksItself);       // on a prefab: its copies go along the ground and turn by a move of their own, by SteerTo (characters3/sys/steer.c)
zox_tag(HeightItself);      // and how high they are is their own doing (one that floats)

typedef struct {
    uint told;              // where in the journal what was last said of it ended
    uint moved;             // where the journal was as the last packet taken was made
    ushort sequence;        // and that one's
    byte any;               // one was, since told
} share_order;

typedef struct {
    ulong number;
    uint place;             // where in the journal it says so
    byte went;              // it's in the journal
} share_gone;

typedef struct {
    trees_numbers told;             // its numbers for what's been told to it
    trees_numbers heard;            // and for what it told
    trees_replay_links waiting;     // links it told of, to what isn't here
    trees_buffer out;               // entries, [size 4][kind] then its bytes, for it
    trees_buffer in;                // and from it
    trees_buffer moves;             // how things go now, for it: each entry's a packet
    trees_buffer moved;             // and from it
    share_order* orders;            // what came last of each thing it told of, by its number
    size_t order_count;
    share_gone* gone;               // numbers of what it was told went: no other's till it has heard that
    size_t gone_count;
    size_t gone_capacity;
    ushort sequence;                // its next packet's
    byte opened;                    // it was asked to tell
    byte asked;                     // it asked to be told
    byte whole;                     // it's told all there is, not only what changed
    byte behind;                    // too much is on its way already: it's told the rest after
    size_t going;                   // how much of it is on its way
    entity terrain;                 // where it looks from (fun/near.c), 0 nowhere yet
    int2 column;
    byte ring;                      // how many columns from it have been gone through, 0 not even its own
} share_peer;
zoxc_dest(SharePeer, share_peer*);

void zox_components_sharing(ecs* world) {
    zoxd_tag(Shared);
    zoxd_tag(SharedAll);
    zoxd_tag(SharedOften);
    zoxd_tag(OwnerOnly);
    zoxd_nf_tag(SharedKind);
    zoxd_not_inherited(SharedKind);
    zoxd_nf_link(SharedSource);
    zoxd_tag(ShareApart);
    zoxd_tag(SharedRoot);
    zoxd_nf_link_owned(OwnerLink);
    zoxd_tag(RunElsewhere);
    zoxd_tag(ShareTaken);
    zoxd_nf_tag(SharedWatched);
    zoxd_tag(ShareIdentify);
    zoxd_tag(ShareDirty);
    zoxd_tag(ShareUpdate);
    zoxd_tag(ShareAsked);
    zoxd_tag(ShareMoved);
    zoxd_tag(ShareHearing);
    zoxd(ShareOften);
    zoxd_not_inherited(ShareOften);
    zoxd(SteerTo);
    zoxd_not_inherited(SteerTo);
    zoxd_tag(WalksItself);
    zoxd_tag(HeightItself);
    zoxd_tag(ShareBroken);
    zoxd_nf_tag(ShareApplying);
    zoxd(ShareNotes);
    zoxd_not_inherited(ShareNotes);
    zoxd(SharePeer);
    zoxd_not_inherited(SharePeer);
}
