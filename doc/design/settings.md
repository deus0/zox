# Settings

## Frame rate

- VSync on: frames wait for the display, one each refresh
- VSync off, an fps of 0: the game runs as fast as it can, never waiting for the display
- an fps above 0: the game caps itself at it
- in VR there is no VSync off: the headset always paces frames to its display (OpenXR's frame wait), so the game asks
  for the display's highest refresh rate (120 on a Quest 3) and runs as fast as it can up to it; the VSync setting
  doesn't apply there
- a Refresh Rate slider (Video), its steps the display's own rates: on a desktop the screen's refresh rates (its
  display modes), in VR the headset's; by default the highest (120 on a Quest 3)
- with VSync off the game runs as fast as it can and the slider is disabled (later, maybe: any fps cap there, to save
  power)

## Post processing

- one toggle, Post Processing (Video), its effects under it: Camera Outlines, Bloom, Tonemap, HDR and Vignette. Off,
  they're all off and hidden in the list (the rows under it move up); on, they show, each its own on or off
- off till a game turns it on as it's imported, `zox_disable_post_processing = 0`; the player's setting is over it (2026-12-28)
- zoxel on desktop: on, with outlines, the soft tonemap, bloom and the vignette on, HDR off

## VR

- Post Processing on by default as on the desktop, the same defaults (never off for today's headset cost). A headset's display is sdr: HDR
  there keeps the view's colours past white for the tonemap and bloom

- no height setting: the wearer's height is measured from the floor each session and after a view reset
  (doc/design/vr.md); only VR's input choices (Stick Select) are settings

## Lag

- the main menu turns settings down by itself if it lags (2026-12-29), so a first game on a slow machine plays well without a visit to the settings
- it waits till loading is done, then a few seconds of slow frames count, not one hitch. Down a step at a time, the dearest first, until it's smooth
- it says so once, what it turned down, with an Undo. What a player has set by hand is never changed, and nothing goes back up by itself
- the lowest step is Minimum, one setting that has everything at its least, what is drawn and how closely things far off are simulated. A player can pick it too
- a menu that's smooth doesn't mean the game is: playing that lags only offers it, as a look that changes in the middle of a fight is worse
