# Modules with many components, to look at

Modules and sub modules that declare more than 40, of the engine's [3305]. Some could be one in a lower module that many use: a generic
value, with a tag for what it means ([coding standards](../engine/coding_standards.md#generic-components-and-tags)). Written by
`bash bsh/lint/components.sh --save`, do not edit.

- Each sub module is counted by itself, not in the one it's in. Tests are left out
- **Values** hold data, **tags** don't. **Pins** are node pins' tags, to go anyway ([nodes](nodes.md))
- Many can be right: a large module has more of all

| Module | Components | Values | Tags | Pins |
|---|---|---|---|---|
| textures | 120 | 20 | 62 | 38 |
| blocks | 114 | 30 | 84 | 0 |
| builder | 105 | 8 | 78 | 19 |
| models | 100 | 23 | 76 | 1 |
| models/flesh | 96 | 11 | 14 | 71 |
| rendering | 94 | 39 | 55 | 0 |
| bones | 85 | 41 | 44 | 0 |
| editor | 75 | 11 | 64 | 0 |
| nodes | 73 | 12 | 47 | 14 |
| parts | 71 | 16 | 55 | 0 |
| _ | 69 | 34 | 35 | 0 |
| levels | 68 | 13 | 51 | 4 |
| sounds | 66 | 21 | 33 | 12 |
| ui/widgets | 65 | 15 | 50 | 0 |
| inputs | 64 | 19 | 45 | 0 |
| pals | 61 | 24 | 37 | 0 |
| neurals | 54 | 42 | 12 | 0 |
| networking | 48 | 34 | 14 | 0 |
| colors | 46 | 15 | 31 | 0 |
| cameras | 45 | 22 | 23 | 0 |
| animations | 43 | 31 | 12 | 0 |
| chunks/chunks3 | 43 | 28 | 15 | 0 |
| ui/interaction | 42 | 17 | 25 | 0 |
| skills | 41 | 14 | 27 | 0 |
| ui | 41 | 12 | 29 | 0 |

## Words many modules name a value by

The last word of values' names, in 5 modules or more and 8 times or more. The same word is often the same thing: `bash bsh/lint/components.sh --list Speed`.

| Word | Values | Modules | Some of them |
|---|---|---|---|
| Position | 40 | 29 | TargetPosition, OscillateStartPosition3D, OscillateDeltaPosition3D, WindowPosition, BlockPosition .. |
| Size | 33 | 22 | Size2, Size3, PixelSize, WindowSize, BlockSize, BlockSize2, ChunkSize, FleshSize, QuadLineSize .. |
| Time | 28 | 22 | DiedTime, FadeOutTime, AnimationStartTime, InsideBlockTime, SwingTime, AirTime, LastCombatTime .. |
| Link | 19 | 6 | SocketLink, FrameBufferLink, RenderBufferLink, ColorsGPULink, MeshCommandGPULink, ComputeGPULink .. |
| Value | 19 | 6 | ByteValue, Byte3Value, IntValue, Int3Value, FloatValue, Float3Value, ColorValue, GeometryValue .. |
| Color | 18 | 9 | BiomeSkyColor, BlockFireColor, BlockUniqueColor, SunColor, Color, SecondaryColor, TertiaryColor .. |
| State | 17 | 10 | AnimationState, SwingState, WalkState, CrouchState, CameraState, CombatState, GameState, LastGameState .. |
| Target | 17 | 13 | Target, ComponentTarget, LerpToTarget, AnimationTarget, SwingTarget, LookTarget, IKTarget, PalmTarget .. |
| Scale | 14 | 10 | BlockScale, WfcFeatureScale, WfcPatternScale, PictureScale, Shape2Scale, Shape3Scale, ClockScale .. |
| Index | 13 | 12 | ActionIndex, AnimationIndex, VoiceIndex, RealButtonIndex, ParticleEmitIndex, PartIndex, PlotLineIndex .. |
| Type | 13 | 12 | ComponentType, DungeonWallType, HitType, DeviceButtonType, PlaceType, MountainType, NetSaidType .. |
| Data | 12 | 11 | DebugLabelData, LineData2D, LineData3D, TaskbarData, PacketData, DoubleData, SoundEffectData .. |
| Links | 11 | 10 | AnimationLinks, BiomeLinks, BlockLinks, ChunkLinks, VoxelLinks, EditsLinks, ContinentLinks .. |
| At | 10 | 7 | AttackAt, MapDrawnAt, PalUsedAt, PalStoredAt, SeenAt, HeardAt, SkillUsedAt, WarmupAt, CooldownAt .. |
| Map | 10 | 6 | IDMap, LandMap, UpliftMap, TemperatureMap, HumidityMap, PopulationMap, TownMap, BiomeMap, HeightMap .. |
| Queue | 9 | 6 | BlockDamageQueue, VoxelNodeQueue, SunlightQueue, LightQueue, DarkQueue, ChunkTransitionQueue .. |
| Rotation | 9 | 7 | EternalRotation, IKTargetRotation, NetRotation, Rotation2, LocalRotation2, Rotation3D, LocalRotation3D .. |
| View | 9 | 6 | FieldOfView, OrbitView, ThemesView, RealmBlocksView, MusicEditorView, GraphView, MusicView .. |
| Dirty | 8 | 8 | EntityDirty, ActiveActionDirty, ChunkLodDirty, DeviceModeDirty, BodyDirty, PlayerStateDirty .. |
| Distance | 8 | 5 | CameraNearDistance, CameraFarDistance, OrbitDistance, FootstepDistance, CollisionDistance, RenderDistance .. |
| Max | 8 | 6 | SystemDeltaMax, DungeonBoundsMax, DoubleDataMax, PlotMax, SkillDamageMax, StatValueMax, ExperienceMax .. |
