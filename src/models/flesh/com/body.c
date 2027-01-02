typedef struct {
    float head;                 // its height, voxels
    float shoulders, hips, waist, frame, muscle, muscle_high, fat, fat_low, jaw, ribs, arm_frame, leg_frame, hips_tall, bust;     // its skeleton's pins
    ModelFeature feature;       // the last one, till another
} ModelBody;                    // what the nodes after a run's skeleton node measure by, gone with the run
zoxc_custom(ModelBody);
