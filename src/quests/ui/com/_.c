zox_tag(MenuQuests);
zox_tag(QuestTracker);
zox_tag(QuestFrame);        // the style of a frame with a quest in it
zox_tag(QuestIcon);
zox_tag(QuestIconLink);
zox_tag(QuestTrackerLink);
zox_tag(QuestTracked);
zox_tag(QuestsDirty);

void zox_components_quests_ui(ecs* world) {
    zoxd_tag(MenuQuests);
    zoxd_tag(QuestTracker);
    zoxd_tag(QuestFrame);
    zoxd_tag(QuestIcon);
    zoxd_nf_link(QuestIconLink);
    zoxd_nf_link(QuestTrackerLink);
    zoxd_nf_link(QuestTracked);
    zoxd_tag(QuestsDirty);
    // which quest a character tracks, a link saved by its quest's persistent ID (saves)
    zox_add(zox_id(QuestTracked), Saved);
    zox_add(zox_id(QuestTracked), SavedLink);
}
