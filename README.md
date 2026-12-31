# Printer Cam Lib

Shared C firmware and Python build tools for the Vision Print Camera 211646. [Hunt](https://github.com/juliendorra/pocket-dimensional-1000), [Cadavre exquis](https://github.com/juliendorra/printer-cam-face-remix) and [Panorama](https://github.com/juliendorra/printer-cam-panorama) each pin an exact commit under `lib/printer-cam`. The library is compiled into each application. No separate installation is needed on the camera.

## Building a game

From a game checkout, run `git submodule update --init lib/printer-cam`. Follow its build instructions with a local [vision-print-cam](https://github.com/jonathanperret/vision-print-cam) checkout, AppoTech SDK, TinyUSB history and OpenRISC toolchain. Python 3.12, git, patch and make are required. The exact upstream revisions are constants in tools/camera.py. Builds export them into ignored output directories. The upstream checkout is left untouched.

To update one game, fetch and check out the desired library commit inside its submodule, build in a fresh output directory, run the tests and commit the gitlink with that game's release notes. Do not follow a moving branch at build time.

## Responsibilities

* **Display and input** — lcd.h, panel.h, glyphs.h, controls.h and shutdown.h provide clipped text, case icons, fixed action positions, French and English labels, RGB565 or indexed rendering, rotation and indexed display output, splash decoding and a 30-step POWER gauge. Hold for 1.5 seconds and release. An early release restores the current screen.
* **Hardware** — camera.py stages the pinned capture, preview and debounced button loop. sensor_boot.py powers a cold sensor before probing and lights the panel after the first frame. hardware.h and lamp.h provide lens, PCM audio and lamp helpers. The sensor retains its existing automatic exposure table. A low-battery prompt accepts valid calibrated SDK samples. Sampling stays disabled in these builds because the ADC reference shares a control register with the sensor and has not been validated on this board.
* **Paper** — job.h accepts a landscape buffer or a PC_STREAM row producer. Preflight, output and continuation read the same image. Feed 80 rows after the final section. Keep thermal, strobe, paper, motor and watchdog checks. print_alert.h only prompts on failure. receipt.h provides row conversion, gap, length and optional ordered screening. composition.h renders a 640 × 480 photograph with fit or crop, pan, rotated labels and wrapping. Each app owns its artwork, layout and style selection.
* **Release and persistence** — release_game.py builds a checked RC1 .pd2 application package. receiver.h and switch.c handle bounded USB requests and hand off to the existing verified updater. The application cannot replace RC1 through this path. journal.h implements the existing mirrored 237-bit discovery format. Only Hunt links the gated save driver. No new flash allocation or format conversion is required.

## Display colours

[Issue #1](https://github.com/juliendorra/printer-cam-lib/issues/1) showed how NV21 averages the chroma of a 2 × 2 block. A letter at an odd coordinate can share its colour with the background. The library uses the second option from the report, following [the JT5295 compositor documentation](https://github.com/jonathanperret/vision-print-cam/blob/d91a62b3894323cca0bc5c759d580f9772aee14b/docs/hardware/soc/display.md). Positions and glyph spacing stay unchanged.

* After the previous transfer finishes, rotate the 320 × 240 image into the existing frame buffer. Overlay 0 reads 320 rows of 240 consecutive bytes. Reserve index 255 for the controller’s run marker. White input 255 maps to palette slot 63 in grey mode.
* Indexed games use 64 RGB565 greys plus their accents. RGB565 games build a fresh palette each frame. At a 256th distinct colour, discard the partial rotation and convert the entire original frame to padded NV21. The next frame is eligible for indexed display again. Define PC_FORCE_NV21 for older simulators without overlay support.
* The staged driver cleans the cache, stops the compositor and writes opaque palette words at 0x50000 before transfer. It retains the existing identity scaler, TE timing and completion checks. The palette and frame stay valid until completion. The paper renderer never uses this path.

Validated with the pinned C SDK and Jonathan’s emulator at d91a62b3. Launch each build with all RAM segments from its manifest. Hunt and Panorama displayed their viewfinders. For Cadavre exquis use the two example scenes with cache simulation, M at 5 s, then SHUTTER at 6.2 and 10 s. At 13 s the 192 × 14 crop at (6, 9) contains 896 mint pixels and 1,792 navy pixels. A physical screen check is still pending. Rebuild each consuming game against the new library revision before testing on hardware.

## Tests

Run the portable tests from this repository.

```sh
cc -std=c11 -Iinclude -Wall -Wextra -Werror -Wno-unused-function tests/test.c -o /tmp/printer-cam-test
/tmp/printer-cam-test
sh tests/panel.sh
```

The following commands use an emulated 2 MiB RC1 fixture, local BootROM and scene. They never open a hardware device. Use the instrumented RC1 update bench from Hunt for install.py and Jonathan's vpcemu-rs for power.py.

```sh
python3 tests/install.py "$BENCH" "$VPC" "$ROM" "$FIXTURE" "$PACKAGE"
python3 tests/power.py "$EMU" "$VPC" "$ROM" "$FIXTURE" "$SCENE" "$PACKAGE"
```

Hunt's recovery/permanent tests cover interrupted saves, cold boot and the WebUSB return path. Use the two-scene bench from Cadavre exquis to compare portrait strips. Compare emulator paper images with the previous release using identical input frames and key sequences.

## Licensing

MIT for original code and documentation. See LICENSE, SDK-LICENSE and UPSTREAM-LICENSE. Camera dumps are excluded and are never distributed here.
