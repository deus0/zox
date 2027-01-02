// a model's light box being made (sys/light_volume.c), gone once it's on the gpu
typedef struct {
    byte stage;                         // light_volume_step's
    int next;                           // the next slice or voxel of it
    int room;                           // places'
    PictureVoxels voxels;
    VoxelsLight light;
    PictureSoften soften;
    int3 low, size;                     // the box, no bigger than it is
    byte4* box;
    double ms;
} LightVolumeWork;

typedef struct {
    LightVolumeWork* value;
} LightVolumeJob;
zoxc_custom(LightVolumeJob);

static void dispose_LightVolumeJob(LightVolumeJob* job) {
    if (job->value) {
        dispose_voxels_light(&job->value->light);
        dispose_picture_soften(&job->value->soften);
        dispose_picture_voxels(&job->value->voxels);
        free(job->value->box);
        free(job->value);
    }
    job->value = NULL;
}

zox_ctor(LightVolumeJob, ptr, { ptr->value = NULL; })
zox_dtor(LightVolumeJob, ptr, { dispose_LightVolumeJob(ptr); })
zox_copy(LightVolumeJob, dst, src, { (void) src; dispose_LightVolumeJob(dst); })
zox_move(LightVolumeJob, dst, src, {
    dispose_LightVolumeJob(dst);
    dst->value = src->value;
    src->value = NULL;
})
