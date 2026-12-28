# Cameras (work in progress)

All three cameras take pictures on the one phone this was tested on: live preview on a
[v4l2loopback](https://github.com/umlaeute/v4l2loopback) device and full resolution stills, with multi-frame stills on
the main camera.

| Camera | Sensor | I2C controller | Tool |
|---|---|---|---|
| Main | OV50D, 4096x3072 | `11db3000` | `ov50d.py` |
| Wide | OV08D, 3264x2448 | `11ed1000` | `ov08d.py` |
| Front | S5KKDS, 3280x2460 | `11ed2000` | `s5kkds.py` |

## What is here

- `vegas-cam-stream.c`: writes frames to memory with the CAMSV image DMA and turns them into pictures (our code).
- `vegas-cam-up`: powers one camera, starts its sensor and the receiver, and runs the program above.
- `power/`: `vegas-cam-power` (sensor supplies, clocks, reset, and the buffer mapping; our code, following the vendor's
  power sequence) and `aw37004-regulator` (the camera LDO chip; **Motorola**'s GPL driver).
- `seninf/`: the CSI receiver. **MediaTek**'s `isp7_1` PHY 2.0 code, unchanged, as Motorola publishes it in
  [kernel-mtk](https://github.com/MotorolaMobilityLLC/kernel-mtk), with our small debugfs wrapper (`main.c`).
- `*.py`: sensor start and stop. The register tables are not copied here: `make-sensor-tables.py` downloads Motorola's
  published drivers (GPL-2.0, MediaTek and Motorola copyright) and writes `sensor_tables.py`.

The camera clock driver (`drivers/clk/mediatek/clk-mt6835-cam.c`, MediaTek's) and the device tree nodes are in the
kernel. So is one fix needed for deep sleep: the camera power domain only shuts down while the `larb14` clock runs.

## Building

    make -C <this tree> O=<build dir> ARCH=arm64 LLVM=1 M=$PWD/vegas/camera/power modules
    make -C <this tree> O=<build dir> ARCH=arm64 LLVM=1 M=$PWD/vegas/camera/seninf modules
    python3 vegas/camera/make-sensor-tables.py

    <aarch64 compiler> -O3 -o vegas-cam-stream vegas/camera/vegas-cam-stream.c -lpthread -lm

On the phone, `vegas-cam-up` expects `vegas-cam-stream` and the sensor tools (with `sensor_tables.py`) in
`/usr/local/bin`, and `aw37004-regulator.ko`, `vegas-cam-power.ko`, `vegas-seninf.ko` and `v4l2loopback.ko` in
`/usr/local/lib/vegas-cam`. The program uses `/dev/mem`, so run both as root:

    vegas-cam-up rear            # or front, wide; the preview appears on /dev/video10
    pkill -USR1 -x vegas-cam-strea   # still: RGB24 in /run/vegas-cam-snap.rgb

Stop it with Ctrl-C or SIGTERM so the camera is switched off; left on, the phone will not reach deep sleep.

To let every program use the camera, with the sensor on only while one is watching, see `src/phone-camera` in
[vegas-arch-linux](https://github.com/TheRealMatthew4/vegas-arch-linux). It includes a small v4l2loopback patch that
browsers need.

## License

`vegas-cam-stream.c` and `vegas-cam-up` are MIT, Copyright (c) 2026 TheRealMatthew4 (text in `LICENSE`). The rest is
GPL-2.0. Each file's SPDX line is authoritative.
