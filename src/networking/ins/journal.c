// what a connection needs to say things to its other side and hear it (fun/journal.c)
void add_net_journal(ecs* world, entity e) {
    zox_add(e, NetJournal);
    zox_add(e, NetEntries);
    zox_set(e, NetJournalSent, { });
    zox_set(e, NetJournalHeard, { });
}
