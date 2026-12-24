#!/usr/bin/python3
# SPDX-License-Identifier: GPL-2.0
"""Write sensor_tables.py from the sensor drivers Motorola publishes under the GPL.

The register tables are MediaTek's and Motorola's. They are read from
github.com/MotorolaMobilityLLC/kernel-mtk, not kept in this repository.
"""
import os, re, sys, urllib.request

BRANCH = 'android-16-release-w1weos36.48-22-3-3-4-7'
BASE = ('https://raw.githubusercontent.com/MotorolaMobilityLLC/kernel-mtk/%s/'
        'drivers/misc/mediatek/imgsensor/src/common/v1_1/' % BRANCH)

def fetch(path):
    with urllib.request.urlopen(BASE + path, timeout=60) as r:
        text = r.read().decode(errors='replace')
    return re.sub(r'//[^\n]*', '', re.sub(r'/\*.*?\*/', '', text, flags=re.S))

def array(text, name):
    body = re.search(r'\b%s\s*\[\s*\]\s*=\s*\{(.*?)\}\s*;' % name, text, re.S).group(1)
    body = re.sub(r'^\s*#.*', '', body, flags=re.M)
    n = [int(x, 0) for x in re.findall(r'\b(?:0[xX][0-9a-fA-F]+|\d+)\b', body)]
    return list(zip(n[::2], n[1::2]))

def main():
    out = {}
    t = fetch('mot_vegas_ov50d_mipi_raw/mot_vegas_ov50d_Sensor_setting.h')
    out['OV50D_INIT'] = sum((array(t, 'addr_data_pair_init_mot_vegas_ov50d_part%d' % i)
                             for i in range(1, 8)), [])
    out['OV50D_PREVIEW'] = array(t, 'addr_data_pair_preview_mot_vegas_ov50d')
    t = fetch('mot_vegas_ov08d_mipi_raw/mot_vegas_ov08d_Sensor_setting.h')
    out['OV08D_PREVIEW'] = array(t, 'addr_data_pair_preview_mot_vegas_ov08d')
    t = fetch('mot_orlando_s5kkds_mipi_raw/mot_orlando_s5kkds_Sensor_setting.h')
    a = 'addr_data_pair_%s_mot_orlando_s5kkds%s'
    out['S5KKDS_INIT_8'] = array(t, a % ('init', '_part1')) + array(t, a % ('init', '_part2'))
    out['S5KKDS_INIT_16'] = array(t, a % ('init', '_part3')) + array(t, a % ('preview', ''))
    # the writes sensor_init() makes between its reset delay and the first table
    c = fetch('mot_orlando_s5kkds_mipi_raw/mot_orlando_s5kkdsmipiraw_Sensor.c')
    f = c[c.index('static void sensor_init(void)'):]
    f = f[f.index('mdelay('):f.index('addr_data_pair_init')]
    out['S5KKDS_PRE_INIT'] = [(int(x, 0), int(y, 0)) for x, y in
                              re.findall(r'write_cmos_sensor\(\s*(0x\w+)\s*,\s*(0x\w+)\s*\)', f)]
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), 'sensor_tables.py')
    with open(path, 'w') as fh:
        fh.write('# SPDX-License-Identifier: GPL-2.0\n# Generated from %s\n' % BASE)
        for k, v in out.items():
            fh.write('%s = %r\n' % (k, v))
    print(path, {k: len(v) for k, v in out.items()})

if __name__ == '__main__':
    main()
