zox_tag(ViewerPicture);     // a picture of a camera's own, moved in by the mouse on it
zox_tag(ViewerLink);        // a player -> the one its mouse is on, or holds
zoxc_float(FlySpeed);       // a viewer's camera that flies: metres a second
typedef struct {
    float3 centre;
    float distance, fitted; // metres from it, and as it opened
} view_orbit;
zoxc(ViewOrbit, view_orbit);    // one that turns round a point instead, looking at it
zox_tag(SceneUI);           // the scene window
zox_tag(SceneCamera);       // its camera: the world's sky and fog are the game camera's
zox_tag(SceneGridButton);
zox_tag(TextureUI);         // a texture viewer's window
zox_tag(ModelUI);           // a model viewer's
zox_tag(ModelView);         // its model, till it's fitted to the view
zox_tag(TextureView);       // the pan view its picture is in
zox_tag(SoundUI);           // a sound player's window
zox_tag(SoundWave);         // its wave
zox_tag(SoundLine);         // where it is
zox_tag(SoundSymbol);       // on its play button, its ActiveState 1 while it plays
// what the mouse and keys mean on a viewer (doc/engine/inputs.md)
zox_tag(ActionViewHold);    // a button
zox_tag(ActionViewLook);    // pixels
zox_tag(ActionViewFly);     // sticks
zox_tag(ActionViewLift);
zox_tag(ActionViewDolly);   // notches
zox_tag(ActionViewSpeed);
zox_tag(MapViewer);           // the mouse is on one
zox_tag(MapViewerHeld);       // and holds it

static void zox_components_viewers(ecs* world) {
    zoxd_tag(ViewerPicture);
    zoxd_nf_link(ViewerLink);
    zoxd_float(FlySpeed);
    zoxd(ViewOrbit);
    zoxd_tag(SceneUI);
    zoxd_tag(SceneCamera);
    zoxd_tag(SceneGridButton);
    zoxd_tag(TextureUI);
    zoxd_tag(TextureView);
    zoxd_tag(ModelUI);
    zoxd_tag(ModelView);
    zoxd_tag(SoundUI);
    zoxd_tag(SoundWave);
    zoxd_tag(SoundLine);
    zoxd_tag(SoundSymbol);
    zoxd_tag(ActionViewHold);
    zoxd_tag(ActionViewLook);
    zoxd_tag(ActionViewFly);
    zoxd_tag(ActionViewLift);
    zoxd_tag(ActionViewDolly);
    zoxd_tag(ActionViewSpeed);
    zoxd_tag(MapViewer);
    zoxd_tag(MapViewerHeld);
}
