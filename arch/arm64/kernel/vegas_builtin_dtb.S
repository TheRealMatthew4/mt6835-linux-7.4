/* SPDX-License-Identifier: GPL-2.0 */
/* Copyright (c) 2026 TheRealMatthew4 */
	.section .rodata, "a"
	.balign 8
	.globl __vegas_builtin_dtb_start
__vegas_builtin_dtb_start:
	.incbin VEGAS_DTB
	.globl __vegas_builtin_dtb_end
__vegas_builtin_dtb_end:
	.balign 8
