# Linux 7.4 for the Motorola Moto G Power 2026

**This repository is the Linux 7.4 kernel for the Moto G Power 2026 (`vegas`, XT2617V, MediaTek MT6835).** It is a
phone, and this is where current work happens. Use the `vegas-7.4` branch.

- **What works, how to build and flash, and the warnings:** [`vegas/README.md`](vegas/README.md). Read the warnings
  before flashing.
- **What changed:** [`CHANGELOG.md`](CHANGELOG.md)

It is based on [Haipeng Lin's](https://github.com/jimmielin) MT6835 port; credits are in `vegas/README.md`. The
kernel's own introduction is in [`README`](README).

| Repository | What it holds |
|---|---|
| **mt6835-linux-7.4** (this one) | Linux 7.4 kernel, drivers and device tree |
| [`vegas-arch-linux`](https://github.com/TheRealMatthew4/vegas-arch-linux) | The Arch Linux system and phone apps that run on this kernel |
| [`mt6835-mainline`](https://github.com/TheRealMatthew4/mt6835-mainline) | Project status and notes, and the older 6.19 work |

Experimental, tested on one phone, no warranty. Do not rely on it for emergency calls.
