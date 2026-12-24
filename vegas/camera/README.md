# Cameras (work in progress)

**This directory does not take pictures on its own yet.** It holds everything up to the point where the camera's data
arrives in the SoC. The program that writes frames to memory (the CAMSV image DMA) and turns them into pictures is not
published: some of its register values were read from the running stock system, and Motorola's source names those
registers without giving values.

With that program, all three cameras have taken pictures on the one phone this was tested on.

| Camera | Sensor | I2C controller | Tool |
|---|---|---|---|
| Main | OV50D, 4096x3072 | `11db3000` | `ov50d.py` |
| Wide | OV08D, 3264x2448 | `11ed1000` | `ov08d.py` |
| Front | S5KKDS, 3280x2460 | `11ed2000` | `s5kkds.py` |

## What is here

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

Put `sensor_tables.py` next to the sensor tools on the phone. Switch the camera off afterwards, or the phone will not
reach deep sleep.

## License

GPL-2.0; each file's SPDX line is authoritative.
