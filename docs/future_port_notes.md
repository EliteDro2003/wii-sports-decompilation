# Notes for the future port

This repository is the matching decompilation only. A native port of Wii Sports, first to PC and then to Meta Quest 3, is planned as a separate repository. These notes were gathered while this repository still had that goal. Move them to the port repository when it exists.

## Chosen route

Run Wii Sports (US) natively on Meta Quest 3, as a source port built from this decompilation, on [Aurora](https://github.com/encounter/aurora) plus OpenXR. Static recompilation and emulation (DolphinXR) were considered and set aside as the main route.

Background research: "Decompiling Wii Sports to run outside the Wii" (private notes).

Within each sport, decompiling camera and input code first helps the port, because the VR layer hooks them. `Equivalent` objects in `configure.py` (built with `--non-matching`) let code that is correct but not matching yet feed the port early.

## References

- [Hottuck71/SportsRecomp](https://github.com/Hottuck71/SportsRecomp) (GPL-3.0, v0.2.0, Dec 2026) already runs Wii Sports US Rev 1 natively on Windows. It is a **static recompilation** (DolRecomp translates `main.dol` to C on the player's PC) plus a hand-written runtime on Aurora and Dawn. It ships no game code or assets and names its hook addresses from ogws's `symbols.txt`. It doesn't help with matching, but its docs record facts the port will need:
  - Aurora fixes (`native/patches/aurora-gx-fixes.patch`). The game draws Mii light maps into the frame buffer lines below the 456-line picture, so the buffer must stay 640×528. A TEV alpha-read bug in Aurora made Mii bodies black. EFB copies need stamps written on the CPU thread.
  - The 2006 SDK's WPAD never reads a remote's own accelerometer calibration, and KPAD status is 0x84 bytes.
  - Per-sport motion thresholds, useful for driving the game from Quest controllers. For example, the Tennis swing detector (`0x8024BE00`) starts at 1.075 g along the remote, and a serve toss is about 2 g out of its face.
  - Its code is GPL-3.0. Reuse ideas and facts, not code, unless the port accepts GPL. Upstream ogws is CC0 and can't take GPL code.
- Precedents:
  - [Dusklight](https://github.com/TwilitRealm/dusklight): the Twilight Princess decomp plus Aurora.
  - [Shipwright-VR (Quest)](https://github.com/ChocoTorp/Shipwright-VR) and [oot-vr](https://github.com/gibranfelix/oot-vr): a decomp running natively on Quest 3 with OpenXR and GLES multiview.
  - [DolphinXR](https://github.com/iChris4/dolphinXR): an emulated baseline on Quest 3.

## Planned phases

### PC source port, flat screen

- [ ] Build ogws game code with Clang/MSVC outside CodeWarrior. Remove MWCC pragmas, inline asm and paired-single intrinsics.
- [ ] Integrate Aurora for GX, DVD (disc image via nod) and CARD/NAND saves
- [ ] Shim the RVL SDK surface the game calls: OS, VI, AX audio, WPAD/KPAD
- [ ] Endianness: byte-swap asset and file loads (big-endian to little-endian)
- [ ] 64-bit: fix 4-byte pointer assumptions in structs and file formats
- [ ] Stub or fill code that isn't decompiled yet, so the game boots to Bowling
- [ ] Check behavior against Dolphin, frame by frame

**Exit:** Bowling playable on PC from source, with mouse or gamepad as the Wii Remote.

### Quest 3

- [ ] Android NDK build and APK, sideloaded via SideQuest/adb; on-device disc import
- [ ] OpenXR session and swapchains in the GX layer (Vulkan or GLES, multiview stereo)
- [ ] Split the fixed 60 Hz game tick from the 72–120 Hz display. Render the latest state with fresh head poses each frame.
- [ ] WPAD/KPAD shim fed by the Touch controllers' poses: accelerometer from motion, IR pointer from aim
- [ ] Bowling VR camera: a head-tracked first-person view at the lane
- [ ] Profile on the XR2 Gen 2: draw calls doubled for stereo, frame-time budget
- [ ] Optional baseline: compare the feel against DolphinXR

**Exit:** Bowling playable in VR, standalone on Quest 3.

## Risks

- **Wii-specific input and audio.** Aurora's README doesn't list WPAD, IR pointer or AX support, so expect to write it.
- **Comfort and polish.** Seated and standing modes, snap turn, vignette, and passthrough for setup.
