zox_tag(Action);
zox_tag(ActionOwnUse);          // used by its own module's system off the trigger, not by Activate and its timers (a pal)
zoxc_entity(ActiveAction);
zoxc_state(ActiveActionDirty);
zoxc_byte(ActionIndex);
zox_tag(HeldAction);
zoxc_double(DropPressed);       // on a player's drop action: when it was pressed, till it is let go or held (sys/drop.c)
zox_tag(ActionHeld);            // an action that's no item -> the realm's item held for it (a pal's ball)
// a character -> what it carries that isn't its own (a shop's ware, its ItemLink the item): in its hand over what's picked on its bar
//  - no slot has it: what's in a slot is its character's, saved with it. This is still where it was taken from
zox_tag(CarryLink);

void zox_components_actions(ecs* world) {
    zoxd_tag(Action);
    zoxd_tag(ActionOwnUse);
    zoxd_entity(ActiveAction);
    zoxd_state(ActiveActionDirty);
    zoxd_byte(ActionIndex);
    zoxd_tag(HeldAction);
    zoxd_double(DropPressed);
    zoxd_nf_link(ActionHeld);
    zoxd_nf_link(CarryLink);
}
