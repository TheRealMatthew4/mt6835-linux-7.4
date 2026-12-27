# Hardware video decoding and encoding (MT6835)

The video decoder and encoder sit behind MediaTek's video coprocessor (VCP). `drv/` starts the coprocessor and passes messages to
it; `vdec/` is MediaTek's V4L2 decoder driver, built for 7.4. It appears as `/dev/video*` and speaks V4L2
memory-to-memory, so ffmpeg's `v4l2m2m` decoders can use it. `venc/` is the matching encoder driver (module
`vegas_venc`), which shares its headers and some of its code with `vdec/`. The userspace side (loader, ffmpeg patch, Firefox
settings) is in [vegas-arch-linux](https://github.com/TheRealMatthew4/vegas-arch-linux) under `src/video/`.

## Where it comes from

`drv/mtk-mbox.c`, `mtk_tinysys_ipi.c`, `mtk_rpmsg_mbox.c`, `vdec/`, `venc/` and their headers are **MediaTek Inc.**'s GPL
drivers (copyright notices kept), as published by Motorola in
[kernel-mtk](https://github.com/MotorolaMobilityLLC/kernel-mtk), tag `MMI-W1WEOS36.48-22-3-3-4-7`, changed to build
and run here. `drv/vegas_vcp.c` follows the start sequence and mailbox layout of the same tree. The coprocessor's own
firmware is **not included**: the phone's boot loader has already loaded it.

## What works (one phone, 2026-12-26)

- H.264, HEVC and VP9 through ffmpeg matched software decoding frame for frame on short test clips.
- H.264 in Firefox, YouTube included. It still decodes after sleep.
- Power: about the same as software at 720p; roughly a fifth less at 1080p in a rough measurement.

Encoder, same phone and date:

- H.264 up to 1920x1080 and HEVC up to 1920x1080 through ffmpeg's `h264_v4l2m2m` and `hevc_v4l2m2m`; 1080p H.264 at
  about 65 frames a second. Same quality after sleep.
- Camera video with microphone sound, recorded from the Camera app (tested in a dark scene only).
- ffmpeg ignores the row padding the driver asks for, so odd widths such as 854 come out garbled.
- The driver always puts the stream headers in with the first frame, whatever the program asks.

Not done or not tried: long recordings, VP9 in Firefox, Chromium, unloading the modules (do not:
it can hang the phone), current drawn asleep with the coprocessor's power domain kept on.

## Build

After the kernel (configured with `arch/arm64/configs/vegas_bringup.config`):

    make -C <this tree> O=<build dir> ARCH=arm64 LLVM=1 M=$PWD/vegas/video/drv modules
    make -C <this tree> O=<build dir> ARCH=arm64 LLVM=1 M=$PWD/vegas/video/vdec \
        KBUILD_EXTRA_SYMBOLS=$PWD/vegas/video/drv/Module.symvers modules
    make -C <this tree> O=<build dir> ARCH=arm64 LLVM=1 M=$PWD/vegas/video/venc \
        KBUILD_EXTRA_SYMBOLS="$PWD/vegas/video/drv/Module.symvers $PWD/vegas/video/vdec/Module.symvers" modules

Also needed from the kernel build: `v4l2-mem2mem.ko` and the `videobuf2-*.ko` modules.

## Loading

Turn on the hypervisor mapping first, then load in order. Turning it on during boot reset the phone.

    echo Y > /sys/module/mtk_iommu/parameters/vegas_hyp_sync
    modprobe vegas_mbox; modprobe vegas_vcp; modprobe vegas_vdec; modprobe vegas_venc
