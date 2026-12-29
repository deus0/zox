// What a connection says to the other side in order, whole and until it's had (fun/journal.c). It's on the connection: any two
//  machines can have one, a client and its host today
zoxc_arrayd(NetJournal, byte);      // the entries the other side hasn't had yet, one after the other
zoxc_arrayd(NetEntries, byte);      // what came from it: the entries to read this frame, then what's not whole yet
zoxc_arrayd(NetLoose, byte);        // packets to go once and never again (fun/loose.c)
zoxc_arrayd(NetLooseHeard, byte);   // and those that came, there for this frame
zoxc_arrayd(NetSegments, byte);     // a room's or net player's: its connections' journal and loose packets of this frame, a NetSegment before each

typedef struct {
    byte4 ip;
    ushort port;
    ushort size;
} NetSegment;

typedef struct {
    uint acked;     // how many bytes the other side had, all that came before NetJournal's first
    int sent;       // how many of NetJournal's have gone out
    double next;    // when they go again if it hasn't had any (zox_current_time)
} NetJournalOut;
zoxc(NetJournalSent, NetJournalOut);

typedef struct {
    uint heard;     // how many bytes came, in order
    int ready;      // how many of NetEntries' are whole entries, there for this frame
} NetJournalIn;
zoxc(NetJournalHeard, NetJournalIn);

zoxc_byte(NetSaidType);     // on what a module says (a tag of its own): the type it registered for it, net_say's
