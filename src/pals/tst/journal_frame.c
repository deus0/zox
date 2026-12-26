// tst: pals_journal_frame, the pals' journals act the frame they're asked to, and are off with no merge otherwise
//  - a bare player with a pal put away, no realm: nothing's written, where each pal is kept is
//  - a pal on the mouse, the mouse gone: in the box at the next frame's end. Its slot let go of it: back in it
//  - asked by a worker to be written (zox_tst_ask, saves): done by that frame's end
//  - one that's to be called out waits for its owner's character: on till it's nobody's
//  - one put away before its body is made waits for its icon: on till it's nobody's
//  - run: bash bsh/tst.sh pals_journal_frame
static entity zox_tst_pjf_player, zox_tst_pjf_pal, zox_tst_pjf_mouse;
static int zox_tst_pjf_now;

// the slot of the box it's in, 0 for none
static entity zox_tst_pjf_slot(ecs* world) {
    entity in = 0;
    zox_each_linked(world, DataLink, zox_tst_pjf_pal, holder) {
        in = zox_has(holder, Slot) && zox_get_parent(world, holder) == pal_box(world, zox_tst_pjf_player) ? holder : in;
    }
    return in;
}

static byte zox_tst_pals_journal_frame_ready(ecs* world) {
    const byte on = !zox_is_disabled(zox_id(pals_journal_system));
    zox_tst_progress(zox_tst_pjf_now);
    switch (zox_tst_pjf_now++) {
        case 0:
            zox_tst_pjf_player = zox_new();
            zox_add(zox_tst_pjf_player, Player);
            zox_add(zox_tst_pjf_player, PalsLoaded);
            zox_tst_pjf_pal = zox_new();
            zox_setv(zox_tst_pjf_pal, PalOrder, 1);
            zox_link(world, zox_tst_pjf_pal, PalOwner, zox_tst_pjf_player);
            zox_tst_pjf_mouse = zox_new();
            zox_add(zox_tst_pjf_mouse, DataMouse);
            zox_link(world, zox_tst_pjf_mouse, DataLink, zox_tst_pjf_pal);
            zox_disable(zox_tst_pjf_pal);
            return 0;
        case 1:     // seen on the mouse, where it's left
        case 2:
            return 0;
        case 3:
            zox_tst_check(!on, "nobody asks, and its merge is there");
            zox_tst_check(!zox_tst_pjf_slot(world), "on the mouse, it's in the box too");
            zox_delete(zox_tst_pjf_mouse);
            return 0;
        case 4:
            zox_tst_check(zox_tst_pjf_slot(world), "the mouse is gone, and it isn't in the box");
            return !zox_tst_pjf_slot(world);
        case 5:
            zox_set_link(world, zox_tst_pjf_slot(world), DataLink, 0);
            return 0;
        case 6:
            zox_tst_check(zox_tst_pjf_slot(world), "its slot let go of it, and it isn't back in one");
            return 0;
        case 7:     // on once more, its slot took it
            return 0;
        case 8:
            zox_tst_check(!on, "it's in its slot, and the merge is there");
            zox_tst_ask(world, zox_tst_pjf_pal, zox_id(PalStored));
            return 0;
        case 9:
            zox_tst_check(!zox_has(zox_tst_pjf_pal, PalStored), "asked to be written, it waits past the frame's end");
            zox_tst_ask(world, zox_tst_pjf_pal, zox_id(PalCalled));
            return 0;
        case 10:
        case 11:
            zox_tst_check(on && zox_has(zox_tst_pjf_pal, PalCalled), "its owner isn't there yet, and nothing waits");
            if (zox_tst_pjf_now == 12) {
                zox_unlink(world, zox_tst_pjf_pal, PalOwner, zox_tst_pjf_player);
            }
            return 0;
        case 12:
            zox_tst_check(!zox_has(zox_tst_pjf_pal, PalCalled), "nobody's, it's still to be called out");
            // its owner's again, put away before its body is made
            zox_link(world, zox_tst_pjf_pal, PalOwner, zox_tst_pjf_player);
            zox_tst_ask(world, zox_tst_pjf_pal, zox_id(PalIconWanted));
            return 0;
        case 32:    // each is tried a few times a second
            zox_tst_check(on && zox_has(zox_tst_pjf_pal, PalIconWanted), "its body is on its way still, and its icon is given up on");
            zox_unlink(world, zox_tst_pjf_pal, PalOwner, zox_tst_pjf_player);
            return 0;
    }
    if (zox_tst_pjf_now <= 32 || (on && zox_tst_pjf_now < 60)) {
        return 0;
    }
    zox_tst_check(!on, "all's done, and its merge is there");
    return 1;
}

static void zox_tst_pals_journal_frame_check(ecs* world) {
    zox_delete(zox_tst_pjf_pal);
    zox_delete(zox_tst_pjf_player);
}
