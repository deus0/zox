zoxc_byte(TimerState);
zoxc_double(DestroyInTime);
zoxc_double(TimerTime);
zoxc_double(TimerRate);
// a clock (sys/clock.c): a realm's, its terrain's, the things in it; paused, a realm's scale is 0 and all under it stop
zoxc_double(ClockTime);     // its seconds passed
zoxc_float(ClockDelta);     // this frame's seconds (0 paused): what its systems move by, not zox_delta_time
zoxc_float(ClockScale);     // its rate of the clock it follows (1, 0 stopped)
zoxc_float(FastStep);      // while it has one the program runs faster: each frame passes this many seconds, however soon it is done (sys/fast.c)
zoxc_double(FastLeft);      // seconds of that to go
zox_tag(KeepsTime);         // others go by its time, so nothing here stops it: a realm's while its game's paused, the app's while its window is minimised.
                            //  Who has a reason sets it (sharing/net, in a room)
zox_tag(ClockLink);         // the clock it follows (a terrain its realm's, a character its terrain's), none the frame's

void zox_components_timing(ecs* world) {
    zoxd_double(ClockTime);
    zoxd_float(ClockDelta);
    zoxd_float(ClockScale);
    zoxd_float(FastStep);
    zoxd_double(FastLeft);
    zoxd_nf_tag(KeepsTime);
    zoxd_nf_link(ClockLink);
    zoxd_byte(TimerState);
    zoxd_double(DestroyInTime);
    zoxd_double(TimerTime);
    zoxd_double(TimerRate);
}
