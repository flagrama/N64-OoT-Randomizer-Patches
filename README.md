# Ocarina of Time N64 Randomizer

This repository houses the code and binary patches and original assets necessary to recreate the Ocarina of Time Randomizer that runs directly on the Nintendo 64 console.

The patches are available both in a single massive patch file for applying to a branch of the [decompilation of Ocarina of Time](https://github.com/zeldaret/oot), and separate individual file patches in the same folder structure as the decompilation.

## Usage

bsdiff patches are available on the [latest release page](https://github.com/flagrama/N64-OoT-Randomizer-Patches/releases/latest).
Most people should choose the `ntsc.bsdiff` file to download.
If you are going to run the ROM directly on a PAL console, or have other reasons for wanting it, download the `pal.bsdiff` file.

You can use [this online patcher](https://kairi003.github.io/bsdiff-wasm/) to apply the patches.
Use the `bspatch` section.
For `OldFile` you want an NTSC 1.0 U version of Ocarina of Time with an extension of `.z64`.
Select the `.bsdiff` file you downloaded above into the `PatchFile` box and click run.

The resulting ROM file should be playable on stock Nintendo 64 consoles.
You don't even need the RAM expansion.

### Emulators

This project will not run properly on the Wii Virtual Console emulator at present.
It will also not work properly on graphics plugins other than Angrylion or ParaLLEl-RDP.
Other emulator inaccuracies may also impact your experience.
The only supported emulator is [ares](https://ares-emu.net/).

## Contributing

Contributions are limited.
There are various factors at work causing this.
If you wish to try and contribute still, start a [Discussion thread](https://github.com/flagrama/N64-OoT-Randomizer-Patches/discussions).

## Thanks
- The original Ocarina of Time decompilation team
- The Python-based Ocarina of Time Randomizer

## Building

Building has only been tested on native Linux. WSL and Docker should work just as well but are untested. macOS may require additional setup not supported here.

### Linux
#### 1. Install build dependencies and clone the repository

Follow the installation instructions on [the decompilation readme](https://github.com/zeldaret/oot?tab=readme-ov-file#the-legend-of-zelda-ocarina-of-time) with the additional step after cloning the repository and changing into the new directory checkout the commit the patch file was made against using git again.

```bash
git checkout eddfd84e2daaa1b2b0499929ce5e92072e060885
```

Continue to follow the README there until you build a working ROM to ensure the build environment is working.
To shortcut some of the setup for randomizer, use pal-1.1 as the base version.
This is not required though, as the remainder of these build instructions will explain to do so too.

#### 2. Download the patch file

Download [the patch file](https://github.com/flagrama/N64-OoT-Randomizer-Patches/releases/download/v1.2.0/patch) and place it in the `oot` folder.

#### 3. Apply the patch file

Use git to apply the `patch` file.

```bash
git apply ./patch
```

#### 4. Prepare a base ROM

Place a copy of the PAL 1.1 ROM inside the `baseroms/pal-1.1/` folder. Also place a copy of the NTSC 1.2 ROM inside `baseroms/ntsc-1.2/`.

Rename the files to `baserom.z64`, `baserom.n64`, or `baserom.v64`, depending on the original extension.

#### 5. Set up the ROM and build process

Set up and extract everything from your ROMs with the following command:

```bash
make setup
```

This downloads some dependencies (from pip), and compiles tools for the build process.
Then it generates new ROMs `baseroms/pal-1.1/baserom-decompressed.z64` and `baseroms/ntsc-1.2/baserom-decompressed.z64`.
It will also extract the individual assets from the ROMs.

#### 6. Build the ROM

Run make with the compress target to build the ROM.
Make sure your path to the project is not too long, otherwise this process may error.

```bash
make compress
```

If all goes well, a new ROM should be built at `build/randomizer/oot-randomizer-compressed.z64`
