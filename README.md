# Sonic Advance 3 (BYOR)

This is a fork of [sonicfanred/sa3](https://github.com/sonicfanred/sa3), a matching decompilation of **Sonic Advance 3** (Europe) (`En,Ja,Fr,De,Es,It`). That repository is our immediate upstream. This fork takes that decompilation and builds it as a native game for macOS and Android, with Lua modding support.

In regards to copyright and repo layout, this repository follows BYOR (Bring Your Own ROM). No ROM binaries or extracted game assets are stored in git. Instead, the game reads the graphics, palettes, audio samples, and data tables from your own `baserom_sa3.gba` when it runs.

## Credits

This project is built on top of [sonicfanred/sa3](https://github.com/sonicfanred/sa3), which is itself a fork of [SAT-R/sa3](https://github.com/SAT-R/sa3). Thank you to all the contributors of SAT-R/sa3 for the decompilation work, tooling, and documentation that sonicfanred/sa3 started from. SAT-R is not our upstream, it is where our upstream came from.

The remainder of the matching decompilation work, as well as the BYOR and editable asset extraction pipeline, was finished with the help of Gemini Swarm agents.

## RE: Modding Policy Update in SAT-R's sa3.

At approximately 1:00 PM UTC, Thursday, December 17, 2026. SAT-R added a policy against forks using AI-assistance. Well after this fork was created and established. It does not formally bar forks from using AI assistance, however, it states that it is explicitly disrespectful to use it in forks and/or modifications. For important context, I want to make this clear. This policy **did not exist at time of fork**. That said, however, **because of these changes**, we will **not be including further contributions from SAT-R** and **constant names have all been made distinct from SAT-R's. Now all constants are named with a distinct naming convention which does not follow SAT-R's.**

This policy does not apply to forks of this fork or mods made of this fork as this fork was made at a time before SAT-R's policy change. You are free to ignore this policy when working with this fork.

## What You Need

You must provide your own legally obtained copy of **Sonic Advance 3 (Europe) (En,Ja,Fr,De,Es,It)** named `baserom_sa3.gba`. The ROM is not needed to build. It is never bundled into the app or the APK, instead the game asks for it the first time it launches.

In regards to the build machine, both the Mac build and the Android build are made on a Mac (Apple Silicon, macOS 13 or newer).

## Building

### macOS

1. Install Xcode Command Line Tools (`xcode-select --install`) and the Homebrew dependencies:

   ```sh
   brew install sdl2 libpng libvorbis libogg pkg-config python
   ```

2. Build:

   ```sh
   make mac -j$(sysctl -n hw.ncpu)
   ```

If everything went right, `make` will finish with `dist/Sonic Advance 3.app`, a self-contained app (arm64, Metal) that can be placed in Applications or anywhere else.

* `make install` copies the app to `/Applications`.
* `make dmg` also makes a disk image of it in `dist/`.
* `make rom` only builds the bare `./sa3` executable, without packaging the app.

On first launch the app asks for your ROM. You can also place `baserom_sa3.gba` at `~/Library/Application Support/sa3mac/SonicAdvance3/` or right beside the app.

### Android (built on macOS)

1. Install a full JDK and the Android command line tools:

   ```sh
   brew install openjdk@21
   brew install --cask android-commandlinetools
   ```

2. Install the SDK pieces the build uses:

   ```sh
   sdkmanager "platforms;android-34" "build-tools;34.0.0" "ndk;27.2.12479018" "cmake;3.22.1"
   ```

3. Tell Gradle where the SDK is by creating `android/local.properties` (this file is gitignored):

   ```
   sdk.dir=/opt/homebrew/share/android-commandlinetools
   ```

4. Build:

   ```sh
   make android
   ```

If everything went right, `make` will finish with `sa3.apk` in the root of this repository (arm64-v8a, OpenGL ES 2, Android 7.0 or newer). That is a debug build, for a release build use `make android ANDROID_VARIANT=Release`.

Install the APK on your phone and pick your ROM from the file picker when the game asks for it.
