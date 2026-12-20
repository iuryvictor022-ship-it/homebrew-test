# Legacy Voxel Research Prototype

An independent, clean-room C++17 voxel sandbox research project. The long-term goal is to evaluate a classic-console-style experience and, only if a legitimate compatible toolchain is available, a possible PS4 homebrew target.

## Important status

This is **not Minecraft** and is not a port of Minecraft Xbox 360 Edition. It contains no Minecraft source code, textures, sounds, maps, branding, or other game assets. It is an original prototype. The current GitHub Actions workflow builds a desktop research executable and a PPM preview; it does **not** create a PS4 executable or PKG.

The project deliberately avoids leaked or proprietary source code. A successful desktop build does not prove PS4 compatibility.

## Implemented

- C++17/CMake project structure.
- Procedural voxel chunk generation with grass, soil, and stone block IDs.
- Visible-face mesh generation to omit hidden internal faces.
- First-person movement and camera look math.
- Grid-based voxel raycasting for selecting blocks.
- Block placement and removal helpers.
- CPU software renderer with perspective projection, depth buffering, face lighting, and a simple sky background.
- GitHub Actions smoke test that generates and uploads `voxel-preview.ppm`.

## Build locally

Requires CMake 3.20+ and a C++17 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/legacy_voxel
```

The program writes `voxel-preview.ppm` in its working directory. Open it with an image viewer that supports PPM, or convert it to PNG with an image tool.

## Current limitations

- The renderer is a CPU proof-of-concept, not a GPU renderer.
- No keyboard/controller input loop or interactive game window yet.
- No collision physics, inventory, crafting, save/load, audio, or multiplayer.
- Chunk boundaries are currently handled as exposed faces; neighboring-chunk culling is not implemented.
- No PS4 SDK/toolchain integration and no installable PKG.

## Next milestones

1. Add deterministic world/chunk coordinates and neighboring-chunk face culling.
2. Add collision and a playable input loop/window on desktop.
3. Add original procedural texture patterns and a simple block selection HUD.
4. Add save/load for this prototype's own world format.
5. Evaluate a legitimate PS4 platform backend only after the desktop prototype is stable and the required development access/toolchain is available.

## Legal and technical boundaries

- Do not add leaked, proprietary, or decompiled Minecraft code.
- Do not include Minecraft textures, sounds, maps, branding, or other copyrighted game assets.
- Use original code and assets, or materials with licenses that permit the intended use.
