// a wire: everything one hears of another
typedef struct {
    entity source, listener;
    byte steers;            // it turns it up or down, not a link
    byte aside;             // another neuron is picked, neither of its ends
} brain_wire;
zoxc(BrainWire, brain_wire);

// a text that shows a number of its Target's, or a field to give it a new one
typedef enum {
    brain_field_says,
    brain_field_sense,
    brain_field_bias,
    brain_field_hold,
    brain_field_threshold,
    brain_field_rate,
    brain_field_weight,     // of the link to [source]
    brain_field_trace,
    brain_field_action,     // these are the brain's
    brain_field_usual,
    brain_field_rewarded,   // the last one, kept on the window
    brain_field_lost,       // times its pendulum lost its footing, of those it was pushed
    brain_field_reward,     // to be given
    brain_field_line,       // any line of its text
    brain_field_count
} brain_field_kind;

typedef struct {
    brain_field_kind kind;
    entity source;
    int index;
} brain_field;
zoxc(BrainField, brain_field);

zox_tag(BrainGlow);         // a neuron's card, its colour what it says
zox_tag(BrainPicture);      // a cluster's, a pixel a neuron
zox_tag(BrainFooting);      // a brain's pendulum from above
zoxc_uint(BrainDrawn);      // on the window: its neurons and links as they were when it was drawn
zoxc_float(BrainRewardSeen);    // on the window: the last reward, past the usual
zox_tag(BrainRedraw);       // its neurons or links are others now
zoxc_byte(BrainAsks);       // a button or menu item: what it asks (brain_asks_*)

static void zox_components_brains(ecs* world) {
    zoxd(BrainWire);
    zoxd(BrainField);
    zoxd_tag(BrainGlow);
    zoxd_tag(BrainPicture);
    zoxd_tag(BrainFooting);
    zoxd_uint(BrainDrawn);
    zoxd_float(BrainRewardSeen);
    zoxd_nf_tag(BrainRedraw);
    zoxd_byte(BrainAsks);
}
