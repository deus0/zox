# Vulkan drivers

Faults of graphics drivers we've met, how each is worked round and how to find the next one. How the backend works is in
[engine/vulkan.md](../engine/vulkan.md), why it's made that way in [features/vulkan.md](../features/vulkan.md).

A driver compiles our shaders again for its own card, so the same shader can be right on one computer and wrong on another.
Players keep old drivers for years: a fault gets a workaround in our code, for every platform, not a check for the card.

## Faults met

| Driver | What's seen | What it does wrong | What we do |
|---|---|---|---|
| NVIDIA 581.80, Windows (RTX 5080, October 2025) | tops of blocks missing, hidden ones drawn | [a byte taken by another cell's shift](#nvidia-a-byte-by-the-wrong-shift-2026-12-27) | `byte_of` in the gpu mesher |
| Adreno 750, Android (Xiaomi 14) | half the terrain's faces missing or bent | [corners stored in a loop lose their places](../features/voxel_meshing.md#android-bugs) | `emit_vertex` and `greedy_vertex`, called once a corner |
| Adreno, Android | a device fault | a command buffer recorded again while it still runs | each submit of a frame has its own ([set/_.c](../../src/graphics/vulkan/set/_.c)) |

Two that looked like a driver's fault and were ours, as other drivers forgave them:

- **radv** (AMD on Linux) left garbage in the alpha of a shader that only writes rgb: a noisy sky and slimes. The value is
  undefined, so `main` is wrapped to write 1 (`vulkan_rgb_output`, [shaders.c](../../src/graphics/vulkan/fun/shaders.c))
- **NVIDIA's OpenGL** crashed in its own thread in 1 of 3 starts: a mesh had fewer colours than vertices

## NVIDIA: a byte by the wrong shift, 2026-12-27

The menu's halls and every world had holes in their floors on Windows. The gpu mesher keeps a chunk's voxels as bytes, four in a
uint, and to know if a voxel's top shows it reads the cell above:

```glsl
uint i = cell(p);
return (voxels[i >> 2] >> ((i & 3u) * 8u)) & 255u;    // wrong on this driver
return (voxels[i >> 2] >> ((i << 3) & 31u)) & 255u;   // the same sum, right
```

For the cell above, the driver read the right uint but shifted it by the voxel's own cell. The other five sides were right.
A solid cell could read as air (a hidden top drawn) and air as solid (a hole).

- **How much**: the menu had 66 faces missing of 3,840 and 3,198 drawn for nothing. A new world (seed 1, 16 seconds in) had
  28,600 missing of 386,750 and about 90,200 for nothing. Both have none wrong now
- **Why it's the driver**: the SPIR-V we give it uses one `i` for both the uint and the shift. Writing the index in other ways
  changed nothing, writing the shift in another way fixed it
- **Not known**: which other versions or cards have it, and if a newer driver is right. It was said to be fine on Linux, with
  no note of the card or driver there
- **Kept out by**: `byte_of` is the one place a byte is taken, for voxels, lights, sides and bones.
  `bash bsh/tst.sh lint_style` fails on the old shift
- **Seen by**: `gpu_mesh`, `gpu_mesh_grow`, `gpu_mesh_materials` and `gpu_vox_colors` (models had it too) fail with the old shift,
  only on such a card: `bash bsh/tst.sh gpu_mesh --vulkan --gpu`

## Finding the next one

1. Is it the gpu's mesh? `bash bsh/tool.sh mesh_faces --menu`, then the same with `--cpu_meshing` after it. Right on the cpu
   and wrong on the gpu: the shader or the driver ([export.md](../howto/export.md))
2. Are the same faces wrong each run? Then it isn't timing: a missing barrier or a race changes from run to run
3. Which faces? Count them by side first. Then find the rule: which cell, read instead of the right one, gives exactly the faces
   that were drawn. All of them fitting one rule is the cause, most of them fitting isn't
4. Change one expression at a time to another way of writing the same sum, with one change that must break it to prove the
   changed shader is the one running. If only the way it's written matters, it's a compiler's
5. Look at the SPIR-V (`shaderc_compile_into_spv_assembly`). Right there and wrong on the card: the driver's. Wrong there:
   shaderc's or ours
6. Work round it in one function, add the pattern to [style.c](../../bsh/lint/style.c) and a row above, with the driver's version

The Vulkan loader ignores `VK_DRIVER_FILES` in a program run as administrator, so a software driver set by it isn't used: check
the `vulkan device` line in the log. The rules for writing these shaders are in
[rendering.md](rendering.md#compute-shaders).
