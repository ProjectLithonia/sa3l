# Sonic Advance 3 Decompilation (BYOR)

This is a matching decompilation of **Sonic Advance 3** (Europe) (`En,Ja,Fr,De,Es,It`). When compiled with your own legally obtained ROM, it produces a 100% byte-matched `sa3.gba` matching:

* `sha1: 685af3a2dc0f1b3f8922e73ec42c1dc92e210e39`

In regards to copyright and repo layout, this repository follows BYOR (Bring Your Own ROM). No ROM binaries or extracted game assets are stored in git. Instead, the build extracts the graphics, palettes, audio samples, and data tables locally from `baserom_sa3.gba` into `extracted/` (which is gitignored) and compiles them back into the ROM.

## Credits

Thank you to all the contributors of [SAT-R/sa3](https://github.com/SAT-R/sa3) for their decompilation work, tooling, and documentation that this project is built on top of.

The remainder of the matching decompilation work, as well as the BYOR and editable asset extraction pipeline, was finished with the help of Gemini Swarm agents.

### RE: Modding Policy Update in SAT-R's sa3.

At approximately 1:00 PM UTC, Thursday, December 17, 2026. Upstream added a policy against forks using AI-assistance. Well after this fork was created and established. It does not formally bar forks from using AI assistance, however, it states that it is explicitly disrespectful to use it in forks and/or modifications while encouraging a nebulous conception of a 'community' to shame and shun those who do it. For important context, I want to make this clear. This policy **did not exist at time of fork**. That said, however, **because of these changes**, we will **not be including further contributions from upstream** and **constant names and naming schemes for future variables that are currently left as placeholders will not match upstream's**. Constant names, code formatting, and so on may also be changed in the future to make this project as distinct from upstream as possible while maintaining a byte identical rom. I want people to keep this in mind before they critique this fork as it was made before the current policy existed. At the time, their read me only said to not use ai-assistance for pull requests.

## What You Need

You must provide your own legally obtained copy of **Sonic Advance 3 (Europe) (En,Ja,Fr,De,Es,It)** named `baserom_sa3.gba` in the root of this repository.

In regards to `agbcc`, Sonic Advance 3 links against newlib math code added to `agbcc`'s libc, so you need a version of [SAT-R/agbcc](https://github.com/SAT-R/agbcc) at commit `cb2282c6509d0f91414db4a50cadaa695c693ed3` or newer (or [jiangzhengwenjz/agbcc](https://github.com/jiangzhengwenjz/agbcc) at `ca3795d8e139d2c79f586f617cac2a3a52fddff5` or newer).

## Building

### Linux (Ubuntu / Debian)

1. Install the required packages and ARM binutils (or [devkitARM](https://devkitpro.org/wiki/Getting_Started)):

   ```sh
   sudo apt update
   sudo apt install build-essential git python3 libpng-dev pkg-config binutils-arm-none-eabi
   ```

2. Clone and install `agbcc` into this repo:

   ```sh
   git clone https://github.com/SAT-R/agbcc.git
   cd agbcc
   ./build.sh
   ./install.sh /path/to/sa3
   cd /path/to/sa3
   ```

3. Place your `baserom_sa3.gba` in the repository root and build:

   ```sh
   make -j$(nproc)
   ```

### Windows

The simplest way on Windows is either **WSL2** (following the Linux steps above) or **MSYS2 / devkitPro**:

1. Install [devkitPro MSYS2](https://devkitpro.org/wiki/Getting_Started) with `devkitARM`.
2. In the MSYS2 MinGW64 shell, install the host build dependencies:

   ```sh
   pacman -S --needed base-devel mingw-w64-x86_64-gcc mingw-w64-x86_64-libpng mingw-w64-x86_64-pkgconf git python make
   ```

3. Clone, build, and install `SAT-R/agbcc` into this repo:

   ```sh
   git clone https://github.com/SAT-R/agbcc.git
   cd agbcc
   ./build.sh
   ./install.sh /path/to/sa3
   cd /path/to/sa3
   ```

4. Place `baserom_sa3.gba` in the repository root and run:

   ```sh
   make -j$(nproc)
   ```

### macOS

1. Install Xcode Command Line Tools (`xcode-select --install`), [devkitARM](https://devkitpro.org/wiki/Getting_Started), and Homebrew dependencies:

   ```sh
   brew install libpng pkg-config python
   ```

2. Build and install `SAT-R/agbcc` into this repo (`./build.sh && ./install.sh /path/to/sa3`).
3. Place `baserom_sa3.gba` in the repository root and build:

   ```sh
   make -j$(sysctl -n hw.ncpu)
   ```

If everything went right, `make` will finish with `sa3.gba: OK`.

## Editing Assets

Once built, editable assets live under `extracted/assets/` (`.png` tilesheets, `.pal` palettes, `.aif` PCM audio samples, and decompressed `.bin` blobs for LZ77/RL assets). If you edit any of those files and run `make rom`, it will automatically recompile the changed asset and rebuild `sa3.gba`.

To reset back to the unmodified matching build at any time:

```sh
make extract
make compare
```
