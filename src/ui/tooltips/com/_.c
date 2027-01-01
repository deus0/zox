typedef struct  {
    byte event;
    entity ui;
    entity tooltip;
    entity data;
} TooltipEventData;

// its letters at the uis' scale, never too small to read: a small scale's were 5 pixels
#define tooltip_font_least 14
static inline byte tooltip_font() {
    return int_max(5 * ui_scale, tooltip_font_least);
}

static inline byte2 tooltip_padding() {
    return (byte2) { tooltip_font() * 3 / 5, tooltip_font() * 2 / 5 };
}

zox_tag(Tooltip);
zox_tag(Tooltipper);
zox_tag(TooltipLink);
zoxc_fixed_string(TooltipText, 512);
zoxc_function(TooltipEvent, byte, ecs*, const TooltipEventData*);

void zox_components_tooltips(ecs* world) {
    zoxd_tag(Tooltip);
    zoxd_tag(Tooltipper);
    zoxd_nf_link(TooltipLink);
    zoxd_fixed_string(TooltipText);
    zoxd(TooltipEvent);
}
