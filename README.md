# Chicken Pie (VST3 for FL Studio)

Plays the embedded song whenever the FL Studio transport is stopped, and pauses it when you hit play
(your own audio then passes through). Two buttons:

- YES, chicken pie: bass + sparkle boost, warm saturation, wider stereo, light reverb, slightly faster.
- NO chicken pie: muffled low-pass, bitcrush, narrow stereo, slowed down with tape wobble, random stutter dropouts (also on FL audio).
- Click the active button again to go back to the plain song.

## Build (Windows, ~10 min first time)
1. Install Visual Studio 2022 (Desktop development with C++), CMake and Git.
2. In this folder:
   cmake -B build -G "Visual Studio 17 2022"
   cmake --build build --config Release --target ChickenPie_VST3
   (the first run downloads JUCE; it copies the plugin to C:\Program Files\Common Files\VST3 - run the
   terminal as Administrator, or copy the .vst3 from build\ChickenPie_artefacts\Release\VST3\ by hand)
3. FL Studio: Options > Manage plugins > Find installed plugins. Load "Chicken Pie" on the Master or a mixer insert.

macOS: use -G Xcode and --target ChickenPie_VST3. Edit the sound in Source/PluginProcessor.cpp (settingsFor).
A Standalone app target is also built, handy for testing without FL.

## Build on GitHub instead (no Visual Studio needed)
Put this whole folder in a GitHub repo (the .github/workflows/build.yml file must keep that exact path).
Push it, open the Actions tab, wait for "Build Chicken Pie" to go green, open the run and download the
ChickenPie-VST3-Windows artifact. Unzip it and copy "Chicken Pie.vst3" into C:\Program Files\Common Files\VST3.
