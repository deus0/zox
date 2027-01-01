zox_tag(Texture);
typedef struct { char value[16]; } TextureFor;
zox_tag(Tilemap);
zox_tag(Tilemap2); // one atlas origin per tile index
zox_tag(FixToLayout);   // snap texture to layout size
zox_tag(TextureDirty);
// types of textures
zox_tag(NoiseTexture);
zox_tag(DirtTexture);
zox_tag(GrassTexture);
zox_tag(SandTexture);
zox_tag(StoneTexture);
zox_tag(ObsidianTexture);
zox_tag(TextureRGB);
zox_tag(GenerateTilemap);    // a tilemap's pixels from its textures, then its uvs (GenerateTilemapUVs, blocks)
zox_tag(GenerateTilemapUVs);
zox_tag(GenerateVoxTexture); // a vox texture baked from its model's side (chunks3)
zoxc_byte(OutlineThickness);
zoxc_byte(FrameCorner);
zoxc_byte(TextureOpen);          // a tile's sides with nothing past them (texture_open_*), its graph's "open"
zox_tag(TextureOdd);             // the odd one of a tile's, its graph's "odd"
zoxc_byte(TextureSpan);          // a tile's picture is of this many tiles each way, so what's on it repeats less
zoxc_byte(TextureSpill);         // the sides a tile's kind lies over another's from (texture_open_*), its graph's "spill"
zoxc_double(AnimateTexture);    // a time an animated texture last changed (cracks' last frame step)
zoxc_byte(TilemapIndex);         // a block's place in its realm's tilemap from 1, where its faces' uvs are (TilemapUVs). None for one that's a model or a liquid. In 2D it's the tile itself
#define tilemap_looks_max 255
zoxc_int2(TilemapSize);
zox_tag(TextureLink);
zox_tag(TextureGraph);       // a texture's graph (ins/graph.c): its processes' variables set from their texture (eve/_.c)
zox_tag(TextureGraphPreview);
zoxc_custom(TextureFor);     // what a texture's graph can be the skin of (shell), by name: a realm has one of those there are for it (find_texture_for)
// texture graphs' nodes (ins/graph.c): each draws on its "texture" input, out its "texture" output to the next
zox_tag(FillNode);           // its "color" over the whole texture, made its size
zox_tag(FillShape2Node);     // its "color" over its region: its "shape" (shapes2), "inset", "width", "corner"
zox_tag(GradientNode);        // its region shaded lighter at its top and darker at its bottom by its "gradient"
zox_tag(BevelNode);          // its region's first ring raised: "light", "dark"
zox_tag(NoiseNode);          // its region brightened by up to its "amount", by its "seed"
zox_tag(OutlineNode);        // its "fill" coloured shape's edge, "thickness" wide, its "color"; no "fill": round what's drawn
zox_tag(VaryNode);           // each pixel's channels varied up to its "amount" either side, by its "seed"
zox_tag(GlowNode);           // its "color" soft round the middle, its "radius" of the texture, its alpha its strength
zox_tag(ShadeNode);          // a model's picture lit by its depth (TextureDepth): "light", "dark", "rim" (gen/shade.c)
zox_tag(BorderNode);         // its region's border, "width" wide, its "color" over it by its alpha
zox_tag(WaterNode);          // ripple frames over its "color", by its "seed", animated (gen/water.c)
// a ground's (fun/ground.c, sys/parts.c): their sides that are open "open" (texture_open_*, the texture's TextureOpen)
zox_tag(TextureCellsNode);          // stones, "count" across, gaps "width" wide in its "color", each its own shade by "amount"
zox_tag(TextureSpecksNode);         // "count" bits of its "color", up to "width" wide
zox_tag(TextureCloudsNode);         // soft patches of its "color", "count" across, as strong as "amount", over a "cover" of it, each begun as slowly as it's "soft"
zox_tag(TextureScratchesNode);      // "count" thin lines of its "color", up to "length" long, "turn" their way and "fan" either side of it
zox_tag(TextureRipplesNode);        // "count" soft bands lighter and darker by "amount"
zox_tag(TextureEdgeNode);           // its "color" along its open "sides", "width" deep and "ragged" more
zox_tag(TextureCornersNode);        // its corners between two open sides cut "round"
zox_tag(TextureSpillNode);         // with "spill" sides, all but a "ragged" band along them cut away: what lies over the tiles of another kind
// a picture's parts (fun/parts.c, sys/parts.c)
zox_tag(TextureBoxNode);     // its "color" in a box at "position" of "size", its corners "round", "amount" shaded under and lit over
zox_tag(TextureLimbNode);    // one hung from "position", "size" its width and length, forward by "turn", back by "bend" at its middle,
                             //  the last "tip" of it "tip color" (a hand), "toe" ahead (a shoe)
// a body (sys/curve.c), its places in pixels of the graph's own size
zox_tag(TextureJointNode);   // a named place, its "at" key poses gone through in a turn of the flow, "of" another joint. The same for all of a picture
zox_tag(TextureKneeNode);    // one between two others, a limb's "length" bent to a side by "bow"
zox_tag(TextureCurveNode);   // a shape "through" joints, "width" wide at each: a limb, a torso. With "length" it hangs on from the last: a scarf, a tail
zox_tag(TextureHairNode);    // a head's locks of hair, each a curve that hangs, placed by its seed; "over" its face or behind it
zox_tag(TextureLeavesNode);  // a clump of "count" leaves of its "size" on a joint, each "width" long (fun/leaves.c)
// values, by the name their variable has (PinOut), for the nodes after them (sys/values.c)
zox_tag(TextureSwatchNode);  // a colour
zox_tag(TexturePickNode);    // one of its colours by the texture's seed
zox_tag(TextureRollNode);    // 1 for "chance" in a hundred of the seeds, else 0
zox_tag(TextureWaveNode);    // a number that swings "amount" either side of "middle", "times" a flow, from "start" of a turn
zox_tag(TextureBeatNode);    // 1 from one part of a flow to another, else 0 (a blink)
zox_tag(TextureFlowNode);    // a flow by its name, "count" frames, its rate or its stride: the waves and beats after it are its own
zox_tag(TextureOutputNode);  // a texture graph's last node: its "texture" input drawn, uploaded
// pin roles of texture nodes (nodes' common ones: PinColor, PinShape, PinSeed)
zox_tag(PinTexture);
zox_tag(PinCorner);
zox_tag(PinInset);
zox_tag(PinWidth);
zox_tag(PinGradient);
zox_tag(PinLight);
zox_tag(PinDark);
zox_tag(PinAmount);
zox_tag(PinCover);           // the share of a texture a node's on
zox_tag(PinSoft);
zox_tag(PinStretch);         // how many times as long as they're high
zox_tag(PinFill);
zox_tag(PinThickness);
zox_tag(PinRim);
zox_tag(PinRadius);
zox_tag(PinShown);           // 0: a part or a ground node is left out
zox_tag(PinUp);              // moves a part up
zox_tag(PinTipColor);
zox_tag(PinToe);
zox_tag(PinTip);
zox_tag(PinBend);
zox_tag(PinTurn);
zox_tag(PinRound);
zox_tag(PinRagged);
zox_tag(PinOf);              // a joint to the one it is on
zox_tag(PinOffset);          // so far from its joints
zox_tag(PinShade);           // how much of a shape is in its shadow's tone, 0 to 1
zox_tag(PinInk);             // what is behind a shape darkened round it
zox_tag(PinHang);            // how far it hangs on past its last joint
zox_tag(PinSwing);           // degrees either way at its end
zox_tag(PinLag);             // of a turn its end is behind its root
zox_tag(PinFan);             // degrees between the first and last lock of hair
zox_tag(PinCurl);            // degrees a lock bends one way and back
zox_tag(PinSide);            // hair's: which way its head looks, 1 to -1
zox_tag(PinLike);            // a pick's colour to be near: the nearest of its is picked
zox_tag(PinOver);            // the hair before the face, not behind the head
zox_tag(PinSides);
zox_tag(PinOpen);
zox_tag(TilemapTextureLinks); // links a tilemap to all its block textures, in order
zoxc_arrayd(TextureData, color)
zoxc_arrayd(TilemapUVs, float2)
// a model's picture's depths, its pixels in order: 0 none of it there, 1 its side's first voxels, one more each voxel in
//  (meshing3's model bake node writes them, the shade and outline nodes read them)
zoxc_arrayd(TextureDepth, byte)
zoxc_byte(VoxBakeSide);         // the side of its model (ModelLink) a texture is of
zoxc_color(GlowColor);          // behind a model's icon, its alpha its strength (0 none)
// animated textures: every frame's pixels back to back, TextureData the one shown (texture_animate_system)
zoxc_arrayd(TextureFrames, color)
zoxc_float(TextureFrameRate);   // frames a second
zoxc_byte(TextureFrame);        // the frame it shows (texture_animate_system)
zoxc_byte(TextureFrameTarget);  // the frame it heads for, a frame at a time (crack_texture_system)
#define texture_pick_most 6
#define texture_flow_most 32     // a flow's frames
zox_tag(TextureGroup);          // a graph with flows made: its flows, their frames (ins/group.c)
zox_tag(TextureFlowNodeLink);   // a frame to its flow's node
zox_tag(TextureColorsLink);     // a texture to its realm: its graph's picks are that one's colours
zox_tag(TextureTile);           // a file's graph that's a tile, its sides to meet
// cracks (gen/crack.c): a cube's voxels each the frame it cracks on (255 never), drawn as a crack vox (models) or on
//  its faces' texture (CrackTexture, the low option)
zoxc_arrayd(VoxCracks, byte)
zox_tag(CrackTexture);

// the frame an animation shows at a time
static inline byte texture_frame_at(double time, float rate, int count) {
    return count > 0 ? (byte) ((long) (time * rate) % count) : 0;
}
// zoxc_entities(TextureLinks)
// Voxes
zox_tag(VoxTexture);
zox_tag(CenterVoxTexture);

void zox_components_textures(ecs* world) {
    // entity types
    zoxd_tag(Texture);    // RGBA
    zoxd_tag(TextureRGB);
    zoxd_tag(Tilemap);
    zoxd_tag(Tilemap2);
    zoxd_tag(VoxTexture);
    // Properties
    zoxd_tag(FixToLayout);
    // Events
    zoxd_tag(TextureDirty);
    zoxd_tag(GenerateTilemap);
    zoxd_tag(GenerateTilemapUVs);
    zoxd_tag(GenerateVoxTexture);
    // Data
    zoxd_byte(TilemapIndex);
    zoxd_byte(OutlineThickness);
    zoxd_byte(FrameCorner);
    zoxd_byte(TextureOpen);
    zoxd_tag(TextureOdd);
    zoxd_byte(TextureSpan);
    zoxd_byte(TextureSpill);
    zoxd_double(AnimateTexture);
    zoxd_int2(TilemapSize);
    zoxd_nf_link(TextureLink);
    zoxd_tag(TextureGraph);
    zoxd_tag(TextureGraphPreview);
    zoxd(TextureFor);
    zoxd_tag(FillNode);
    zoxd_tag(FillShape2Node);
    zoxd_tag(GradientNode);
    zoxd_tag(BevelNode);
    zoxd_tag(NoiseNode);
    zoxd_tag(OutlineNode);
    zoxd_tag(VaryNode);
    zoxd_tag(BorderNode);
    zoxd_tag(GlowNode);
    zoxd_tag(ShadeNode);
    zoxd_tag(WaterNode);
    zoxd_tag(TextureCellsNode);
    zoxd_tag(TextureSpecksNode);
    zoxd_tag(TextureCloudsNode);
    zoxd_tag(TextureScratchesNode);
    zoxd_tag(TextureRipplesNode);
    zoxd_tag(TextureEdgeNode);
    zoxd_tag(TextureCornersNode);
    zoxd_tag(TextureSpillNode);
    zoxd_tag(TextureBoxNode);
    zoxd_tag(TextureLimbNode);
    zoxd_tag(TextureSwatchNode);
    zoxd_tag(TexturePickNode);
    zoxd_tag(TextureRollNode);
    zoxd_tag(TextureWaveNode);
    zoxd_tag(TextureBeatNode);
    zoxd_tag(TextureFlowNode);
    zoxd_tag(TextureJointNode);
    zoxd_tag(TextureKneeNode);
    zoxd_tag(TextureCurveNode);
    zoxd_tag(TextureHairNode);
    zoxd_tag(TextureLeavesNode);
    zoxd_tag(TextureOutputNode);
    zoxd_tag(PinTexture);
    zoxd_tag(PinCorner);
    zoxd_tag(PinInset);
    zoxd_tag(PinWidth);
    zoxd_tag(PinGradient);
    zoxd_tag(PinLight);
    zoxd_tag(PinDark);
    zoxd_tag(PinAmount);
    zoxd_tag(PinCover);
    zoxd_tag(PinSoft);
    zoxd_tag(PinStretch);
    zoxd_tag(PinFill);
    zoxd_tag(PinThickness);
    zoxd_tag(PinRim);
    zoxd_tag(PinRadius);
    zoxd_tag(PinShown);
    zoxd_tag(PinUp);
    zoxd_tag(PinTipColor);
    zoxd_tag(PinToe);
    zoxd_tag(PinTip);
    zoxd_tag(PinBend);
    zoxd_tag(PinTurn);
    zoxd_tag(PinRound);
    zoxd_tag(PinOf);
    zoxd_tag(PinOffset);
    zoxd_tag(PinShade);
    zoxd_tag(PinInk);
    zoxd_tag(PinSwing);
    zoxd_tag(PinLag);
    zoxd_tag(PinSide);
    zoxd_tag(PinLike);
    zoxd_tag(PinOver);
    zoxd_tag(PinHang);
    zoxd_tag(PinFan);
    zoxd_tag(PinCurl);
    zoxd_tag(PinRagged);
    zoxd_tag(PinSides);
    zoxd_tag(PinOpen);
    zoxd_nf_links(TilemapTextureLinks);
    zoxd_arrayd(TextureData);
    zoxd_arrayd(TilemapUVs);
    zoxd_arrayd(TextureDepth);
    zoxd_byte(VoxBakeSide);
    zoxd_color(GlowColor);
    zoxd_arrayd(TextureFrames);
    zoxd_float(TextureFrameRate);
    zoxd_byte(TextureFrame);
    zoxd_byte(TextureFrameTarget);
    zoxd_tag(TextureGroup);
    zoxd_nf_link(TextureFlowNodeLink);
    zoxd_nf_link(TextureColorsLink);
    zoxd_tag(TextureTile);
    zoxd_arrayd(VoxCracks);
    zoxd_tag(CrackTexture);
    // Generation Types (obsolete)
    zoxd_tag(NoiseTexture);
    zoxd_tag(DirtTexture);
    zoxd_tag(GrassTexture);
    zoxd_tag(SandTexture);
    zoxd_tag(StoneTexture);
    zoxd_tag(ObsidianTexture);
    zoxd_tag(CenterVoxTexture);
}
