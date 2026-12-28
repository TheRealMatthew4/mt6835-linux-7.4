// SPDX-License-Identifier: GPL-2.0
/*
 * Run here:  sed -n "/vegas-ui-step begin/,/vegas-ui-step end/p" ../src/mtk_battery_algo.c > /tmp/ui_step.inc
 *            cc -I/tmp -o /tmp/t ui_step_test.c && /tmp/t
 * the display against a battery whose charge is known */
#include <stdio.h>
#include <stdlib.h>
#include "ui_step.inc"
static int run(int ui, int soc, int full, int ma, int secs, int goal, int *max)
{
	double true_soc = soc, car = 0; int prev = 0, used, up = 0;
	while (ma < 0 ? true_soc > goal : true_soc < goal) {
		car += ma * 10.0 * secs / 3600; true_soc += ma * 10.0 * secs / 3600 * 10000 / full;
		int st = vegas_ui_step((int)car - prev, ui, (int)true_soc, full, &used);
		prev += used; ui += st; if (ui > 10000) ui = 10000; if (abs(st) > *max) *max = abs(st);
		if (++up > 1000000) return -1;
	}
	return ui;
}
#define T(name, lo, hi, ...) do { int m = 0, u = run(__VA_ARGS__, &m); printf("%-42s display %6.2f %%  biggest step %.2f\n", name, u / 100.0, m / 100.0); if (u < lo || u > hi) bad = 1; } while (0)
int main(void)
{
	int bad = 0, F = 51220;
	T("night, 350 mA, 75 -> 44 (old: 26)", 4350, 4450, 7500, 7500, F, -350, 60, 4400);
	T("deep sleep, 19 mA, 75 -> 44", 4350, 4450, 7500, 7500, F, -19, 60, 4400);
	T("fast charge 4.9 A, 20 -> 80", 7900, 8100, 2000, 2000, F, 4900, 60, 8000);
	T("trickle 100 mA, 90 -> 98", 9700, 9850, 9000, 9000, F, 100, 60, 9800);
	T("display 25 low, charge 60 -> 95", 9000, 9500, 3500, 6000, F, 2700, 60, 9500);
	T("display 25 high, use 50 -> 5", 500, 900, 7500, 5000, F, -350, 60, 500);
	puts(bad ? "FAILED" : "all ok"); return bad;
}
