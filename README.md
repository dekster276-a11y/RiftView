# RiftView

RiftView — Alpha 3 by ItsTelberYT

Step through a Nether portal, turn around, and look back at the world you just left. Move from side to side and the view shifts with your camera, revealing blocks hidden behind nearby structures.

RiftView creates a 3D snapshot of the blocks around each exit. Travel through a portal once per session to link both sides. The preview refreshes on later visits and includes animated water and lava.

Open LeviLauncher’s Mod Menu to enable RiftView, adjust preview detail and viewing distance, or toggle the frame glow. Fast Travel shortens the wait inside a portal in Survival.

This alpha supports single-player worlds on Minecraft Bedrock 1.26.71.01 for Android ARM64 with LeviLauncher. The preview uses simplified block graphics. Live mobs and interactions across dimensions are unsupported, and the game may still show a loading screen.

## Installation

Import the .levipack into LeviLauncher and enable the package. Enable RiftView in Mod Menu. Test on a copy of your world. If the purple portal surface shows through, increase Preview Offset. Reduce Preview Detail if performance drops.

## Building

Use Linux, Android NDK r28c, Git and Python 3. Set ANDROID_NDK_HOME and run ./build.sh. Dependencies are pinned in the script. The package is written to out/. The native library checks the exact game build ID before installing hooks.

Run the simulation tests after building with the following commands.

    g++ -std=c++20 -O2 test.cpp -o out/test
    ./out/test

## Credits

Includes code adapted from QYCottage/BedrockTools and EnhancedFallingTrees. See the included license files.
