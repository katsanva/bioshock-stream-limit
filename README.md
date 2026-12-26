# BioshockStreamLimit

An ASI plugin for BioShock Remastered that lets the engine stream textures up to 4096 pixels. It works on its own
and beside the BioShock VR mod, which relies on it for HD texture packs.

## What it changes

`BioshockHD.exe` reads streamed textures through one buffer of 5,882,264 bytes (`0x59C198`) and skips any texture
larger than that: a 2048 texture with its mips fits, a 4096 one does not. A texture pack therefore had to embed its
4096 textures in the maps, where they fill the 32-bit address space.

At start-up, before the engine allocates the buffer, the plugin raises the buffer and its four size checks to 22 MB
(`0x1600000`). The five operands and the buffer pointer are at fixed RVAs of one build: the Steam "Legacy Edition" of
2026-12-11 (PE `TimeDateStamp` `0x6B1C5B22`, `SizeOfImage` `0x01B94000`). They were found by static analysis of that
executable and checked in the running game. The plugin changes nothing when:

- the executable is another build,
- any operand holds an unexpected value,
- all five are already raised (a second copy of the plugin),
- the engine already has its buffer.

`BioshockStreamLimit.log`, next to the plugin, records which of these happened.

The plugin installs into `Build/Final/BioPlugins`, the folder of BioShock: Legacy Edition Plugin Loader. It also loads
through [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) from `Build/Final/plugins`, as an early
plugin (`UAL_EARLY`). Either loader has to load it before the engine allocates its buffer. Player instructions are in
[dist/README.txt](dist/README.txt).

## Build

Windows, Visual Studio 2022 and CMake 3.20 or newer:

```
cmake -S . -B build -A Win32
cmake --build build --config Release
ctest --test-dir build -C Release
```

The plugin is `build/Release/BioshockStreamLimit.asi`. The patch logic in `src/patch.cpp` has no Windows
dependency, so `tests/patch_test.cpp` also builds and runs on other systems.

## Releases

A tag `vX.Y.Z` runs `.github/workflows/release.yml`: it builds the plugin, attaches
`BioshockStreamLimit-X.Y.Z.zip` to a GitHub release and, when the repository has the `NEXUS_MOD_ID` and
`NEXUS_FILE_ID` variables and the `NEXUSMODS_API_KEY` secret, adds the zip to the Nexus Mods file as a new version.
The Nexus file must exist first: the upload API only adds versions to an existing file.

## License

MIT, see [LICENSE](LICENSE).
