# Legacy Voxel PS4 Research

An independent, clean-room research prototype exploring a classic-console-style voxel sandbox for PlayStation 4 homebrew development.

## Important status

This repository is **not Minecraft**, does not contain Minecraft source code or game assets, and is not a port of the original Xbox 360 game. It is an original prototype scaffold. No PS4 executable or PKG is produced by the current workflow.

The public MinecraftLCE-7thGen repository explicitly describes its contents as leaked original source code and says its PS4/Orbis build was not tested. This project therefore does not copy, import, or depend on that code.

## Current milestone

- Establish a clean C++ project structure.
- Build and run a tiny platform-neutral core on GitHub Actions.
- Keep rendering, input, world simulation, save data, and platform integration separated so they can be implemented and tested independently.
- Treat PS4 support as a later, separately validated target requiring legitimate PlayStation development access and a compatible toolchain.

## Build locally

Requires CMake 3.20+ and a C++17 compiler.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
./build/legacy_voxel
```

## Next engineering milestones

1. Add deterministic voxel chunk/world data structures.
2. Add a small CPU-side mesh generator and tests.
3. Add an original renderer abstraction and input abstraction.
4. Add save/load for the prototype's own world format.
5. Evaluate a legitimate PS4 platform backend only after the desktop prototype is stable.

## Legal and technical boundaries

- Do not add leaked, proprietary, or decompiled Minecraft code.
- Do not include Minecraft textures, sounds, maps, branding, or other copyrighted game assets.
- Use original code and assets, or materials with licenses that permit the intended use.
- A successful desktop build does not imply PS4 compatibility.
