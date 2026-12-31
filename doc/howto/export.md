# Looking at what the game really holds

`--export` writes entities to a file as they are: the ones you pick, every child under them, and only the parts you ask for.
Use it when a picture or a test can't say what's wrong: missing faces, wrong uvs, lights or voxels. It's in every build, so
a problem seen on one computer in a release build can be written there and looked at on another.

## Are any faces missing?

```sh
bash bsh/tool.sh mesh_faces --seed 6            # a new world, checked at 30 and 60 seconds
bash bsh/tool.sh mesh_faces --seed 6 --move     # the player put away a chunk at a time, then far: chunks change their detail
bash bsh/tool.sh mesh_faces --menu              # the menu's halls
```

Each side of each voxel is checked against the triangles drawn there. It exits 1 if any are wrong, with each chunk's place:

| Column | Is |
|---|---|
| owed | sides that need a face |
| missing | holes: owed, none drawn |
| extra | drawn and hidden, or drawn twice: they cost, and are seen through water |
| turned | drawn the wrong way round, so not seen from outside |
| of chunks still changing | not wrong: a chunk's voxels change before its mesh does |

- *Between lods* is a border where two details meet, *between chunks* one where they're the same
- A release build on this computer's gpu. `--software` draws on the cpu instead: wrong on one and right on the other is the
  driver's or the shader's
- Holes on screen while every settled face is right: the drawing or an old gpu driver, not the meshes (the menu on Windows,
  2026-12-27). Not every PC can update its driver, so the engine works round it ([vulkan.md](../modules/vulkan.md))
- The files stay in `tst/mesh_faces`. One from another computer: `bash bsh/tool.sh mesh_faces <file>`

## Writing what you need

While it runs, by the control pipe ([playtest.md](playtest.md)):

```sh
bash bsh/tool.sh play look "export target all,mesh /tmp/it.bin"     # what's under the mouse
```

Or by itself, on any computer: a file with a line for each, `<seconds> <from> <parts> <file>`, and the game quits after the last.

```sh
echo "30 chunks3.ChunkLinks blocks.BlockScale,chunks3.ChunkPosition,voxels:chunks3.ChunkPosition /tmp/land.bin" > asks.txt
./zoxel.bin --autostart --export asks.txt
```

**From** is one of:

- a component's name: every entity with it (`chunks3.ChunkLinks` the terrains, `characters.Character` everyone)
- an entity's name or its number
- `target`, what's under the mouse (the pipe only)

**Parts**, with commas between:

| Part | Writes |
|---|---|
| `rendering.RenderDepth` | a component's bytes, a tag, or a link's targets, by its module and name |
| `all` | every plain component, tag and link an entity has, not those holding arrays or that don't fragment |
| `voxels` | its voxels at every depth, those drawn by entities of their own as air |
| `materials` | the materials of its chunk's list, by voxel |
| `mesh` | what's drawn: `vertices`, `indices`, `uvs`, `colors`, `lights`, read back from the gpu if they were made there |
| `mesh:rendering.ChunkMesh` | any part, only for entities with that component. A world's furniture is most of its size |

## Reading a file

A tool in C includes [export_read.c](../../bsh/tools/export_read.c): `export_load(path)`, then each entity's parts by
name, see [mesh_faces.c](../../bsh/tools/mesh_faces.c). What the bytes are is at the top of
[export.c](../../src/debug/dbg/export.c). The game only writes, tools judge.
