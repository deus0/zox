// two that stand, pressed together (fun/crowd.c)
const float crowd_press = 10.0f;    // metres a second, a second: how hard at most, on the lighter of them (about its weight), so it's never thrown
const float crowd_out = 12.0f;      // of how deep they're in each other, a second: they ease apart
const float crowd_lean = 0.25f;     // of a push, to the side they slip past by
const float crowd_lean_past = 0.3f;  // sliding by at this share of how fast they close, it doesn't lean: between walls it had them through each other
const float crowd_drive = 1.0f;     // metres a second, a second: walking into another by more, one of two gives way
