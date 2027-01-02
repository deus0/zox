typedef struct {
    int3 low, high;             // its voxels' box, of the cloth's model. None: high.x 0
    byte on;                    // it hangs on the one before it, 0 on the hips
} wear_hang_box;
zoxc_arrayd(WearHangs, wear_hang_box);  // a cloth's model: each bone of the pieces that hang from it, its voxels' parts past those it was made round (sys/hang.c)
