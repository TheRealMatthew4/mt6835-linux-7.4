// SPDX-License-Identifier: MIT
/*
 * vegas-cam-stream: CAMSV image DMA to /dev/videoN (v4l2loopback) for the Moto G Power 2026
 * (MT6835), with a small software ISP and multi-frame stills.
 *
 * Copyright (c) 2026 TheRealMatthew4
 *
 * vegas-cam-stream [/dev/video10] [rggb|grbg|ov50d]
 * SIGUSR1 saves a full resolution RGB24 picture to /run/vegas-cam-snap.rgb
 */
#include <glob.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>
#include <linux/videodev2.h>
#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#define IOVA_BASE0  0xC8100000UL
#define IOVA_BASE1  0xC9100000UL
#define BUF_MAP_SZ  0x1000000UL
#define MAX_STRIDE  5120
#define SAMPLE_W    1024
#define SAMPLE_H    768
#define OUT_W       768
#define OUT_H       1024
#define OUT_Y_SIZE  (OUT_W * OUT_H)
#define OUT_UV_SIZE (OUT_Y_SIZE / 4)
#define OUT_SIZE    (OUT_Y_SIZE + 2 * OUT_UV_SIZE)
#define NTHREADS    4

enum sensor_type { SENS_OV08D = 0, SENS_S5KKDS = 1, SENS_OV50D = 2 };

static int g_src_w = 3264;
static int g_src_h = 2448;
static int g_src_stride = 4080;
static int g_bl = 64;
static int g_ccm[9] = { 408, -112, -40,  -56, 360, -48,  -20, -104, 380 };

static float read_zoom(void) {
    FILE *f = fopen("/run/vegas-cam-zoom", "r");
    if (!f) return 1.0f;
    float z = 1.0f;
    if (fscanf(f, "%f", &z) != 1) z = 1.0f;
    fclose(f);
    if (z < 1.0f) z = 1.0f;
    if (z > 4.0f) z = 4.0f;
    return z;
}

static volatile int running = 1;
static volatile int snap_req = 0;
static void on_sig(int sig) { (void)sig; running = 0; }
static void on_snap(int sig) { (void)sig; snap_req = 1; }

static inline void wr32(volatile uint32_t *base, uint32_t off, uint32_t val) {
    base[off >> 2] = val;
}
static inline uint32_t rd32(volatile uint32_t *base, uint32_t off) {
    return base[off >> 2];
}

/* bus numbers differ between kernels: find the controller by its address */
static int open_sensor_bus(const char *ctrl) {
    char pat[128], dev[64];
    glob_t g;
    int fd = -1;
    snprintf(pat, sizeof(pat), "/sys/bus/platform/devices/%s.i2c/i2c-*", ctrl);
    if (glob(pat, 0, NULL, &g) == 0) {
        snprintf(dev, sizeof(dev), "/dev/%s", strrchr(g.gl_pathv[0], '/') + 1);
        fd = open(dev, O_RDWR);
        globfree(&g);
    }
    return fd;
}

static void i2c_wr16(int fd, uint16_t addr, uint16_t reg, uint16_t val) {
    uint8_t b[4] = { (uint8_t)(reg >> 8), (uint8_t)(reg & 0xFF), (uint8_t)(val >> 8), (uint8_t)(val & 0xFF) };
    struct i2c_msg msg = { .addr = addr, .flags = 0, .len = 4, .buf = b };
    struct i2c_rdwr_ioctl_data data = { .msgs = &msg, .nmsgs = 1 };
    ioctl(fd, I2C_RDWR, &data);
}

static void i2c_wr8(int fd, uint16_t addr, uint8_t reg, uint8_t val) {
    uint8_t b[2] = { reg, val };
    struct i2c_msg msg = { .addr = addr, .flags = 0, .len = 2, .buf = b };
    struct i2c_rdwr_ioctl_data data = { .msgs = &msg, .nmsgs = 1 };
    ioctl(fd, I2C_RDWR, &data);
}

static void i2c_wr16_8(int fd, uint16_t addr, uint16_t reg, uint8_t val) {
    uint8_t b[3] = { (uint8_t)(reg >> 8), (uint8_t)(reg & 0xFF), val };
    struct i2c_msg msg = { .addr = addr, .flags = 0, .len = 3, .buf = b };
    struct i2c_rdwr_ioctl_data data = { .msgs = &msg, .nmsgs = 1 };
    ioctl(fd, I2C_RDWR, &data);
}

static void apply_sensor_ae(int i2c_fd, int sens, float ev_scale) {
    if (i2c_fd < 0) return;
    if (sens == SENS_S5KKDS) {
        int total = (int)(ev_scale * 2048.0f);
        if (total < 8) total = 8;
        if (total > 4800 * 16) total = 4800 * 16;
        int exp = total > 4800 ? 4800 : total;
        int gain = (total * 32) / exp;
        if (gain < 32) gain = 32;
        if (gain > 512) gain = 512;
        i2c_wr16(i2c_fd, 0x2d, 0x0202, (uint16_t)exp);
        i2c_wr16(i2c_fd, 0x2d, 0x0204, (uint16_t)gain);
    } else if (sens == SENS_OV50D) {
        int total = (int)(ev_scale * 1600.0f);
        if (total < 8) total = 8;
        /* Dim light: go past one video frame (up to 2x, the frame rate halves) the sensor allows it. */
        if (total > 7800 * 16) total = 7800 * 16;
        int exp = total > 7800 ? 7800 : total;
        int gain = (total * 256) / exp;
        if (gain < 256) gain = 256;
        if (gain > 4096) gain = 4096;
        int sh2 = exp << 1;
        /* frame length (VTS, 7840 by default) has to stay above the exposure */
        int vts = sh2 + 40 > 7840 ? sh2 + 40 : 7840;
        i2c_wr16_8(i2c_fd, 0x10, 0x380e, (uint8_t)((vts >> 8) & 0xFF));
        i2c_wr16_8(i2c_fd, 0x10, 0x380f, (uint8_t)(vts & 0xFF));
        i2c_wr16_8(i2c_fd, 0x10, 0x3500, (uint8_t)((sh2 >> 16) & 0xFF));
        i2c_wr16_8(i2c_fd, 0x10, 0x3501, (uint8_t)((sh2 >> 8) & 0xFF));
        i2c_wr16_8(i2c_fd, 0x10, 0x3502, (uint8_t)(sh2 & 0xFF));
        i2c_wr16_8(i2c_fd, 0x10, 0x3508, (uint8_t)((gain >> 8) & 0xFF));
        i2c_wr16_8(i2c_fd, 0x10, 0x3509, (uint8_t)(gain & 0xFF));
    } else {
        int total = (int)(ev_scale * 1024.0f);
        if (total < 4) total = 4;
        if (total > 2400 * 15) total = 2400 * 15;
        int exp = total > 2400 ? 2400 : total;
        int gain = (total * 16) / exp;
        if (gain < 16) gain = 16;
        if (gain > 248) gain = 248;
        i2c_wr8(i2c_fd, 0x10, 0xfd, 0x01);
        i2c_wr8(i2c_fd, 0x10, 0x03, (uint8_t)(exp >> 8));
        i2c_wr8(i2c_fd, 0x10, 0x04, (uint8_t)(exp & 0xFF));
        i2c_wr8(i2c_fd, 0x10, 0x24, (uint8_t)gain);
        i2c_wr8(i2c_fd, 0x10, 0x01, 0x03);
    }
}

static int setup_hw(int mem_fd, int buf_fd, volatile uint32_t **sv_out, uint8_t **buf0_out, uint8_t **buf1_out) {
    /* let the camera larbs go through the IOMMU (SMI_LARB_NONSEC_CON, F_MMU_EN in mtk-smi.c) */
    uint32_t larbs[2] = { 0x1A001000, 0x1A002000 };
    for (int i = 0; i < 2; i++) {
        volatile uint32_t *l = mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, larbs[i]);
        if (l != MAP_FAILED) {
            for (uint32_t o = 0x380; o < 0x3C0; o += 4) wr32(l, o, 1);
            munmap((void *)l, 0x1000);
        }
    }

    volatile uint32_t *sv = mmap(NULL, 0x1000, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, 0x1A092000);
    uint8_t *buf0 = mmap(NULL, BUF_MAP_SZ, PROT_READ | PROT_WRITE, MAP_SHARED, buf_fd, IOVA_BASE0);
    uint8_t *buf1 = mmap(NULL, BUF_MAP_SZ, PROT_READ | PROT_WRITE, MAP_SHARED, buf_fd, IOVA_BASE1);
    if (sv == MAP_FAILED || buf0 == MAP_FAILED || buf1 == MAP_FAILED) return -1;

    wr32(sv, 0x134, 0);
    wr32(sv, 0x014, 0);
    wr32(sv, 0x010, 0);
    wr32(sv, 0x020, 1);
    for (int i = 0; i < 100 && (rd32(sv, 0x020) & 3) != 3; i++) usleep(1000);
    wr32(sv, 0x020, 4);
    wr32(sv, 0x020, 0);

    wr32(sv, 0x018, 0x800FFFFF);
    wr32(sv, 0x01C, 0xFFFFFFFF);
    /*
     * Write all of these, zeros included: the block keeps them while the camera is switched off.
     * Every bit set in 0x030, 0x04C and 0x130, and bit 17 of 0x2D0, is needed: clearing any one
     * of them breaks the picture on at least one camera. The rest is zero or the power-on value.
     */
    wr32(sv, 0x02C, 0x10);
    wr32(sv, 0x030, 0x5);
    wr32(sv, 0x038, 0);
    wr32(sv, 0x048, 0);
    wr32(sv, 0x04C, 0x49);
    wr32(sv, 0x138, g_src_w << 16);
    wr32(sv, 0x13C, g_src_h << 16);
    wr32(sv, 0x130, 0x2001);
    wr32(sv, 0x2D0, 0x000C0010 | (1u << 17));
    wr32(sv, 0xA00, 0);
    wr32(sv, 0x800, 0);
    wr32(sv, 0x418, 0);
    wr32(sv, 0x420, IOVA_BASE0);
    wr32(sv, 0x424, 0);
    wr32(sv, 0x428, 0);
    wr32(sv, 0x430, g_src_stride - 1);
    wr32(sv, 0x434, g_src_h - 1);
    wr32(sv, 0x438, (uint32_t)g_src_stride);
    wr32(sv, 0x010, 0x00000015);
    wr32(sv, 0x014, 1);

    *sv_out = sv;
    *buf0_out = buf0;
    *buf1_out = buf1;
    return 0;
}

static inline uint8_t clamp_u8(int v) {
    return v < 0 ? 0 : (v > 255 ? 255 : (uint8_t)v);
}

/* Lens falloff of the OV50D module, measured from a photo of a plain ceiling (our own measurement,
 * fit of ln(level) = c1*r2 + c2*r4 + c3*r6 with r2 = 1 in the corners, black level removed).
 * Colour is corrected fully; brightness only partly (power 0.8) so the corners don't get noisy. */
static uint16_t g_shade[3][256];
static int g_shade_on;

static void build_shading(void) {
    static const float c[3][3] = { { -2.1651f, 1.214f, -0.3557f },     /* red */
                                   { -1.8857f, 0.8834f, -0.2063f },    /* green */
                                   { -1.8994f, 0.7726f, -0.0928f } };  /* blue */
    for (int i = 0; i < 256; i++) {
        float q = (float)i / 255.0f, l[3];
        for (int k = 0; k < 3; k++) l[k] = -(c[k][0] * q + c[k][1] * q * q + c[k][2] * q * q * q);
        for (int k = 0; k < 3; k++)
            g_shade[k][i] = (uint16_t)(expf(0.8f * l[1] + (l[k] - l[1])) * 1024.0f + 0.5f);
    }
    g_shade_on = 1;
}

static inline int shade_px(int v, int gain) {
    int o = (((v > g_bl ? v - g_bl : 0) * gain) >> 10) + g_bl;
    return o > 1023 ? 1023 : o;
}

static inline void shade(int *r, int *g, int *b, int x, int y) {
    if (!g_shade_on) return;
    int dx = x - g_src_w / 2, dy = y - g_src_h / 2;
    int corner = (g_src_w / 2) * (g_src_w / 2) + (g_src_h / 2) * (g_src_h / 2);
    int i = (dx * dx + dy * dy) / (corner / 255);
    if (i > 255) i = 255;
    *r = shade_px(*r, g_shade[0][i]);
    *g = shade_px(*g, g_shade[1][i]);
    *b = shade_px(*b, g_shade[2][i]);
}

static inline void isp_pixel(int r_raw, int g_raw, int b_raw,
                             int rg_fp, int bg_fp, const uint8_t lut[1024],
                             int *r_out, int *g_out, int *b_out) {
    int bl = g_bl;
    int ceil_v = 1023 - bl;
    int rn = r_raw > bl ? r_raw - bl : 0;
    int gn = g_raw > bl ? g_raw - bl : 0;
    int bn = b_raw > bl ? b_raw - bl : 0;

    int r_lin = (rn * rg_fp) >> 8;
    int g_lin = gn;
    int b_lin = (bn * bg_fp) >> 8;
    if (r_lin > ceil_v) r_lin = ceil_v;
    if (g_lin > ceil_v) g_lin = ceil_v;
    if (b_lin > ceil_v) b_lin = ceil_v;

    int r_c = (g_ccm[0] * r_lin + g_ccm[1] * g_lin + g_ccm[2] * b_lin) >> 8;
    int g_c = (g_ccm[3] * r_lin + g_ccm[4] * g_lin + g_ccm[5] * b_lin) >> 8;
    int b_c = (g_ccm[6] * r_lin + g_ccm[7] * g_lin + g_ccm[8] * b_lin) >> 8;
    if (r_c < 0) r_c = 0; else if (r_c > 1023) r_c = 1023;
    if (g_c < 0) g_c = 0; else if (g_c > 1023) g_c = 1023;
    if (b_c < 0) b_c = 0; else if (b_c > 1023) b_c = 1023;

    *r_out = lut[r_c];
    *g_out = lut[g_c];
    *b_out = lut[b_c];
}

struct prev_task {
    int y_start, y_end;
    const uint8_t *buf;
    uint8_t *y_plane, *u_plane, *v_plane;
    const uint8_t *lut;
    int is_grbg, rg_fp, bg_fp;
    int crop_w, crop_h, off_x, off_y;
    uint64_t sum_r, sum_g, sum_b;
    uint64_t hi_r, hi_g, hi_b;
    uint64_t ae_sum;
    uint32_t wb_cnt, hi_cnt, ae_cnt, clip_cnt, tot_cnt;
};

static void *prev_worker(void *arg) {
    struct prev_task *t = (struct prev_task *)arg;
    uint8_t row0_buf[MAX_STRIDE] __attribute__((aligned(16)));
    uint8_t row1_buf[MAX_STRIDE] __attribute__((aligned(16)));
    int stride = g_src_stride;
    int is_grbg = t->is_grbg, rg_fp = t->rg_fp, bg_fp = t->bg_fp;
    const uint8_t *lut = t->lut;
    int crop_w = t->crop_w, crop_h = t->crop_h, off_x = t->off_x, off_y = t->off_y;

    uint64_t sum_r = 0, sum_g = 0, sum_b = 0;
    uint64_t hi_r = 0, hi_g = 0, hi_b = 0, ae_sum = 0;
    uint32_t wb_cnt = 0, hi_cnt = 0, ae_cnt = 0, clip_cnt = 0, tot_cnt = 0;

    for (int oy = t->y_start; oy < t->y_end; oy++) {
        int sy = off_y + (((oy * (crop_h >> 1)) / SAMPLE_H) << 1);
        const uint8_t *src0 = t->buf + (size_t)sy * stride;
        memcpy(row0_buf, src0, stride);
        memcpy(row1_buf, src0 + stride, stride);
        int dx = SAMPLE_H - 1 - oy;
        int uv_x = dx >> 1;
        int uv_col = (dx & 1) == 0;
        int in_center_y = (oy >= SAMPLE_H / 4 && oy < (SAMPLE_H * 3) / 4);
        int do_stats = (oy & 1) == 0;

        for (int ox = 0; ox < SAMPLE_W; ox++) {
            int sx = off_x + (((ox * (crop_w >> 1)) / SAMPLE_W) << 1);
            int boff = (sx >> 2) * 5;
            int shift = (sx & 2) ? 20 : 0;
            uint64_t w0 = (uint64_t)row0_buf[boff] | ((uint64_t)row0_buf[boff+1]<<8) |
                          ((uint64_t)row0_buf[boff+2]<<16) | ((uint64_t)row0_buf[boff+3]<<24) |
                          ((uint64_t)row0_buf[boff+4]<<32);
            uint64_t w1 = (uint64_t)row1_buf[boff] | ((uint64_t)row1_buf[boff+1]<<8) |
                          ((uint64_t)row1_buf[boff+2]<<16) | ((uint64_t)row1_buf[boff+3]<<24) |
                          ((uint64_t)row1_buf[boff+4]<<32);
            int p00 = (int)((w0 >> shift) & 0x3FF);
            int p01 = (int)((w0 >> (shift + 10)) & 0x3FF);
            int p10 = (int)((w1 >> shift) & 0x3FF);
            int p11 = (int)((w1 >> (shift + 10)) & 0x3FF);

            int r_raw, g_raw, b_raw;
            if (is_grbg) {
                g_raw = (p00 + p11) >> 1;
                r_raw = p01;
                b_raw = p10;
            } else {
                r_raw = p00;
                g_raw = (p01 + p10) >> 1;
                b_raw = p11;
            }
            shade(&r_raw, &g_raw, &b_raw, sx, sy);

            if (do_stats && (ox & 1) == 0) {
                int bl = g_bl;
                int rn = r_raw > bl ? r_raw - bl : 0;
                int gn = g_raw > bl ? g_raw - bl : 0;
                int bn = b_raw > bl ? b_raw - bl : 0;
                if (gn > 10 && g_raw < 900 && r_raw < 900 && b_raw < 900) {
                    sum_r += (uint64_t)rn;
                    sum_g += (uint64_t)gn;
                    sum_b += (uint64_t)bn;
                    wb_cnt++;
                    if (gn > 350 && rn > 180 && bn > 180) {
                        hi_r += (uint64_t)rn;
                        hi_g += (uint64_t)gn;
                        hi_b += (uint64_t)bn;
                        hi_cnt++;
                    }
                }
                tot_cnt++;
                if (g_raw >= 920 || r_raw >= 920 || b_raw >= 920) clip_cnt++;
                if (in_center_y && ox >= SAMPLE_W / 6 && ox < (SAMPLE_W * 5) / 6) {
                    ae_sum += (uint64_t)gn;
                    ae_cnt++;
                }
            }

            int r, g, b;
            isp_pixel(r_raw, g_raw, b_raw, rg_fp, bg_fp, lut, &r, &g, &b);

            t->y_plane[ox * OUT_W + dx] = clamp_u8(((66 * r + 129 * g + 25 * b + 128) >> 8) + 16);
            if (uv_col && (ox & 1) == 0) {
                int uv_idx = (ox >> 1) * (OUT_W >> 1) + uv_x;
                t->u_plane[uv_idx] = clamp_u8(((-38 * r - 74 * g + 112 * b + 128) >> 8) + 128);
                t->v_plane[uv_idx] = clamp_u8(((112 * r - 94 * g - 18 * b + 128) >> 8) + 128);
            }
        }
    }

    t->sum_r = sum_r; t->sum_g = sum_g; t->sum_b = sum_b;
    t->hi_r = hi_r; t->hi_g = hi_g; t->hi_b = hi_b;
    t->ae_sum = ae_sum;
    t->wb_cnt = wb_cnt; t->hi_cnt = hi_cnt; t->ae_cnt = ae_cnt;
    t->clip_cnt = clip_cnt; t->tot_cnt = tot_cnt;
    return NULL;
}

struct snap_task {
    int cy_start, cy_end;
    const uint16_t *bayer;
    uint8_t *rgb;
    const uint8_t *lut;
    int w, h, crop_w, crop_h, off_x, off_y;
    int is_grbg, rg_fp, bg_fp;
};

static void *snap_worker(void *arg) {
    struct snap_task *t = (struct snap_task *)arg;
    int w = t->w, h = t->h, crop_w = t->crop_w, crop_h = t->crop_h;
    int off_x = t->off_x, off_y = t->off_y;
    int is_grbg = t->is_grbg, rg_fp = t->rg_fp, bg_fp = t->bg_fp;
    const uint8_t *lut = t->lut;

    for (int cy = t->cy_start; cy < t->cy_end; cy++) {
        int y = off_y + cy;
        int ym = y ? y - 1 : 1;
        int yp = (y < h - 1) ? y + 1 : h - 2;
        const uint16_t *rm = t->bayer + (size_t)ym * w;
        const uint16_t *rc = t->bayer + (size_t)y * w;
        const uint16_t *rp = t->bayer + (size_t)yp * w;
        int dx = crop_h - 1 - cy;

        for (int cx = 0; cx < crop_w; cx++) {
            int x = off_x + cx;
            int xm = x ? x - 1 : 1;
            int xp = (x < w - 1) ? x + 1 : w - 2;
            int c = rc[x];
            int havg = (rc[xm] + rc[xp]) >> 1;
            int vavg = (rm[x] + rp[x]) >> 1;
            int hv = (rc[xm] + rc[xp] + rm[x] + rp[x]) >> 2;
            int diag = (rm[xm] + rm[xp] + rp[xm] + rp[xp]) >> 2;

            int r_raw, g_raw, b_raw;
            int p = ((y & 1) << 1) | (x & 1);
            if (is_grbg) {
                if (p == 0)      { r_raw = havg; g_raw = c;  b_raw = vavg; }
                else if (p == 1) { r_raw = c;    g_raw = hv; b_raw = diag; }
                else if (p == 2) { r_raw = diag; g_raw = hv; b_raw = c; }
                else             { r_raw = vavg; g_raw = c;  b_raw = havg; }
            } else {
                if (p == 0)      { r_raw = c;    g_raw = hv; b_raw = diag; }
                else if (p == 1) { r_raw = havg; g_raw = c;  b_raw = vavg; }
                else if (p == 2) { r_raw = vavg; g_raw = c;  b_raw = havg; }
                else             { r_raw = diag; g_raw = hv; b_raw = c; }
            }

            shade(&r_raw, &g_raw, &b_raw, x, y);
            int r, g, b;
            isp_pixel(r_raw, g_raw, b_raw, rg_fp, bg_fp, lut, &r, &g, &b);
            size_t o = ((size_t)cx * crop_h + dx) * 3;
            t->rgb[o] = (uint8_t)r;
            t->rgb[o + 1] = (uint8_t)g;
            t->rgb[o + 2] = (uint8_t)b;
        }
    }
    return NULL;
}

/* ---- multi-frame stills: average a short burst to cut the grain ---- */
#define BURST 6

static void unpack_raw10(const uint8_t *hw_buf, uint16_t *out, int w, int h, int stride) {
    uint8_t row[MAX_STRIDE] __attribute__((aligned(16)));
    for (int y = 0; y < h; y++) {
        memcpy(row, hw_buf + (size_t)y * stride, stride);
        uint16_t *dst = out + (size_t)y * w;
        for (int x = 0; x < w; x += 4) {
            int o = (x >> 2) * 5;
            uint64_t v = (uint64_t)row[o] | ((uint64_t)row[o+1] << 8) | ((uint64_t)row[o+2] << 16) |
                         ((uint64_t)row[o+3] << 24) | ((uint64_t)row[o+4] << 32);
            dst[x] = v & 0x3FF;           dst[x+1] = (v >> 10) & 0x3FF;
            dst[x+2] = (v >> 20) & 0x3FF; dst[x+3] = (v >> 30) & 0x3FF;
        }
    }
}

/* How far the picture moved since the first frame, in whole Bayer cells (even pixels). */
static void find_shift(const uint16_t *ref, const uint16_t *img, int w, int h, int *sx, int *sy) {
    uint64_t best = UINT64_MAX;
    int bx = 0, by = 0;
    for (int pass = 0; pass < 2; pass++) {
        int step = pass ? 2 : 8, range = pass ? 6 : 48, cx = bx, cy = by;
        best = UINT64_MAX;
        for (int dy = cy - range; dy <= cy + range; dy += step)
            for (int dx = cx - range; dx <= cx + range; dx += step) {
                uint64_t sad = 0;
                for (int y = 64; y < h - 64; y += 32)
                    for (int x = 64; x < w - 64; x += 32) {
                        const uint16_t *a = ref + (size_t)y * w + x;
                        const uint16_t *b = img + (size_t)(y + dy) * w + x + dx;
                        /* one 2x2 cell is a brightness sample */
                        sad += abs((a[0] + a[1] + a[w] + a[w+1]) - (b[0] + b[1] + b[w] + b[w+1]));
                    }
                if (sad < best) { best = sad; bx = dx; by = dy; }
            }
    }
    *sx = bx; *sy = by;
}

/* Returns the merged frame (caller frees), or NULL to fall back to the single frame. */
static uint16_t *merge_burst(const uint8_t *first, volatile uint32_t *sv, uint8_t *bufs[2],
                             const uint32_t iovas[2], int *cur) {
    int w = g_src_w, h = g_src_h, stride = g_src_stride;
    size_t n = (size_t)w * h;
    uint16_t *ref = malloc(n * 2), *img = malloc(n * 2), *sum = malloc(n * 2);
    uint8_t *cnt = malloc(n);
    int used = 1;
    if (!ref || !img || !sum || !cnt) { free(ref); free(img); free(sum); free(cnt); return NULL; }
    unpack_raw10(first, ref, w, h, stride);
    memcpy(sum, ref, n * 2);
    memset(cnt, 1, n);
    for (int f = 1; f < BURST && running; f++) {
        int i;
        for (i = 0; i < 600 && running; i++) {
            if (rd32(sv, 0x01C) & 0x408) break;
            usleep(300);
        }
        if (i == 600) break;
        wr32(sv, 0x134, 0);
        const uint8_t *buf = bufs[*cur];
        *cur ^= 1;
        wr32(sv, 0x420, iovas[*cur]);
        wr32(sv, 0x01C, 0xFFFFFFFF);
        wr32(sv, 0x134, 1);
        unpack_raw10(buf, img, w, h, stride);
        int dx, dy, matched = 0;
        find_shift(ref, img, w, h, &dx, &dy);
        for (int y = 0; y < h; y++) {
            if (y + dy < 0 || y + dy >= h) continue;
            int x0 = dx < 0 ? -dx : 0, x1 = dx > 0 ? w - dx : w;
            const uint16_t *r = ref + (size_t)y * w, *m = img + (size_t)(y + dy) * w + dx;
            uint16_t *acc = sum + (size_t)y * w;
            uint8_t *c = cnt + (size_t)y * w;
            for (int x = x0; x < x1; x++) {
                /* anything further off than the noise can explain has moved: leave it out */
                if (abs((int)m[x] - (int)r[x]) <= 28 + (r[x] >> 3)) { acc[x] += m[x]; c[x]++; matched++; }
            }
        }
        used++;
        fprintf(stderr, "vegas-cam-stream: burst frame %d shift %d,%d matched %d%%\n", f, dx, dy,
                (int)(100.0 * matched / n));
    }
    for (size_t i = 0; i < n; i++) ref[i] = (uint16_t)((sum[i] + cnt[i] / 2) / cnt[i]);
    free(img); free(sum); free(cnt);
    fprintf(stderr, "vegas-cam-stream: merged %d frames\n", used);
    return ref;
}

static void save_fullres_snap(const uint8_t *hw_buf, const uint16_t *merged, int is_grbg,
                              int rg_fp, int bg_fp, const uint8_t lut[1024], float zoom) {
    int w = g_src_w, h = g_src_h, stride = g_src_stride;
    int crop_w = ((int)(w / zoom)) & ~1;
    int crop_h = ((int)(h / zoom)) & ~1;
    if (crop_w < 256) crop_w = 256;
    if (crop_h < 256) crop_h = 256;
    int off_x = ((w - crop_w) >> 1) & ~1;
    int off_y = ((h - crop_h) >> 1) & ~1;

    uint16_t *bayer = malloc((size_t)w * h * sizeof(uint16_t));
    uint8_t *rgb = malloc((size_t)crop_w * crop_h * 3);
    uint8_t row_buf[MAX_STRIDE] __attribute__((aligned(16)));
    if (!bayer || !rgb) {
        free(bayer);
        free(rgb);
        return;
    }

    int y0 = off_y > 0 ? off_y - 1 : 0;
    int y1 = (off_y + crop_h < h) ? off_y + crop_h + 1 : h;
    if (merged)
        memcpy(bayer, merged, (size_t)w * h * sizeof(uint16_t));
    for (int y = y0; y < y1 && !merged; y++) {
        memcpy(row_buf, hw_buf + (size_t)y * stride, stride);
        uint16_t *dst = bayer + (size_t)y * w;
        for (int x = 0; x < w; x += 4) {
            int boff = (x >> 2) * 5;
            uint64_t word = (uint64_t)row_buf[boff] | ((uint64_t)row_buf[boff+1]<<8) |
                            ((uint64_t)row_buf[boff+2]<<16) | ((uint64_t)row_buf[boff+3]<<24) |
                            ((uint64_t)row_buf[boff+4]<<32);
            dst[x]     = (uint16_t)(word & 0x3FF);
            dst[x + 1] = (uint16_t)((word >> 10) & 0x3FF);
            dst[x + 2] = (uint16_t)((word >> 20) & 0x3FF);
            dst[x + 3] = (uint16_t)((word >> 30) & 0x3FF);
        }
    }

    /* calibration: with this flag file present, also save the untouched sensor values */
    if (access("/run/vegas-cam-rawdump", F_OK) == 0) {
        FILE *rf = fopen("/run/vegas-cam-raw.bin", "wb");
        if (rf) {
            fwrite(bayer + (size_t)0, sizeof(uint16_t), (size_t)w * h, rf);
            fclose(rf);
        }
    }

    pthread_t th[NTHREADS];
    struct snap_task st[NTHREADS];
    for (int i = 0; i < NTHREADS; i++) {
        st[i] = (struct snap_task){
            .cy_start = (crop_h * i) / NTHREADS,
            .cy_end = (crop_h * (i + 1)) / NTHREADS,
            .bayer = bayer, .rgb = rgb, .lut = lut,
            .w = w, .h = h, .crop_w = crop_w, .crop_h = crop_h,
            .off_x = off_x, .off_y = off_y,
            .is_grbg = is_grbg, .rg_fp = rg_fp, .bg_fp = bg_fp,
        };
        if (i < NTHREADS - 1) pthread_create(&th[i], NULL, snap_worker, &st[i]);
    }
    snap_worker(&st[NTHREADS - 1]);
    for (int i = 0; i < NTHREADS - 1; i++) pthread_join(th[i], NULL);

    FILE *sf = fopen("/run/vegas-cam-snap.size", "w");
    if (sf) {
        fprintf(sf, "%d %d\n", crop_h, crop_w);
        fclose(sf);
    }
    FILE *fp = fopen("/run/vegas-cam-snap.rgb.tmp", "wb");
    if (fp) {
        size_t total = (size_t)crop_w * crop_h * 3;
        if (fwrite(rgb, 1, total, fp) == total) {
            fclose(fp);
            rename("/run/vegas-cam-snap.rgb.tmp", "/run/vegas-cam-snap.rgb");
        } else {
            fclose(fp);
            unlink("/run/vegas-cam-snap.rgb.tmp");
        }
    }
    free(bayer);
    free(rgb);
}

static void build_tone_lut(uint8_t lut[1024], float gain) {
    for (int i = 0; i < 1024; i++) {
        float x = (float)i * gain * 1.68f / 959.0f;
        float y = x / (1.0f + 0.14f * x);
        if (y > 1.0f) y = 1.0f;
        float g = (y <= 0.0031308f) ? (12.92f * y) : (1.055f * powf(y, 1.0f / 2.4f) - 0.055f);
        /* pull the milky shadow veil down to deep blacks */
        g = (g - 0.048f) / 0.952f;
        if (g < 0.0f) g = 0.0f;
        if (g > 1.0f) g = 1.0f;
        g = g * g * (3.0f - 2.0f * g) * 0.55f + g * 0.45f;
        lut[i] = clamp_u8((int)(g * 253.0f + 0.5f));
    }
}

/* Dim light leaves coloured speckle. Blur only the colour planes (9x9 box, i.e. 18x18 picture
 * pixels) and average them over time where they barely change; brightness keeps every detail. */
static void smooth_chroma(uint8_t *plane, uint8_t *prev) {
    enum { W = OUT_W / 2, H = OUT_H / 2, R = 4, N = 2 * R + 1 };
    static uint8_t tmp[W * H];
    int col[W] = {0};
    for (int y = 0; y < H; y++) {
        const uint8_t *in = plane + y * W;
        int sum = 0;
        for (int i = -R; i <= R; i++) sum += in[i < 0 ? 0 : i];
        for (int x = 0; x < W; x++) {
            tmp[y * W + x] = (uint8_t)((sum + N / 2) / N);
            sum += in[x + R + 1 < W ? x + R + 1 : W - 1] - in[x > R ? x - R : 0];
        }
    }
    for (int i = -R; i <= R; i++)
        for (int x = 0; x < W; x++) col[x] += tmp[(i < 0 ? 0 : i) * W + x];
    for (int y = 0; y < H; y++) {
        const uint8_t *add = tmp + (y + R + 1 < H ? y + R + 1 : H - 1) * W;
        const uint8_t *sub = tmp + (y > R ? y - R : 0) * W;
        for (int x = 0; x < W; x++) {
            int v = (col[x] + N / 2) / N, p = prev[y * W + x];
            if (p && abs(v - p) < 10) v = (3 * p + v + 2) / 4;
            plane[y * W + x] = prev[y * W + x] = (uint8_t)v;
            col[x] += add[x] - sub[x];
        }
    }
}

int main(int argc, char **argv) {
    const char *vdev = (argc > 1) ? argv[1] : "/dev/video10";
    int sens = SENS_OV08D;
    if (argc > 2) {
        if (strcmp(argv[2], "grbg") == 0) sens = SENS_S5KKDS;
        else if (strcmp(argv[2], "ov50d") == 0) sens = SENS_OV50D;
    }
    if (sens == SENS_OV50D) {
        g_src_w = 4096;
        g_src_h = 3072;
        g_src_stride = 5120;
        g_bl = 64;
    } else if (sens == SENS_S5KKDS) {
        g_bl = 64;
    } else {
        /* OV08D wide: slightly stronger green separation & black floor */
        g_bl = 72;
        int ov08d_ccm[9] = { 440, -148, -36,  -72, 392, -64,  -20, -136, 412 };
        memcpy(g_ccm, ov08d_ccm, sizeof(g_ccm));
    }
    int is_grbg = (sens == SENS_S5KKDS || sens == SENS_OV50D);
    if (sens == SENS_OV50D) build_shading();
    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);
    signal(SIGUSR1, on_snap);

    int mem_fd = open("/dev/mem", O_RDWR | O_SYNC);
    int buf_fd = open("/dev/mem", O_RDWR);
    if (mem_fd < 0 || buf_fd < 0) { perror("open /dev/mem"); return 1; }

    volatile uint32_t *sv = NULL;
    uint8_t *bufs[2] = { NULL, NULL };
    uint32_t iovas[2] = { (uint32_t)IOVA_BASE0, (uint32_t)IOVA_BASE1 };
    if (setup_hw(mem_fd, buf_fd, &sv, &bufs[0], &bufs[1]) < 0) { perror("setup_hw"); return 1; }

    int i2c_fd = open_sensor_bus(sens == SENS_S5KKDS ? "11ed2000" : (sens == SENS_OV50D ? "11db3000" : "11ed1000"));

    int vfd = open(vdev, O_RDWR);
    if (vfd < 0) { perror("open v4l2"); return 1; }

    struct v4l2_format fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    fmt.fmt.pix.width = OUT_W;
    fmt.fmt.pix.height = OUT_H;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUV420;
    fmt.fmt.pix.sizeimage = OUT_SIZE;
    fmt.fmt.pix.field = V4L2_FIELD_NONE;
    if (ioctl(vfd, VIDIOC_S_FMT, &fmt) < 0) { perror("VIDIOC_S_FMT"); return 1; }

    uint8_t *yuv = malloc(OUT_SIZE);
    uint8_t *y_plane = yuv;
    uint8_t *u_plane = yuv + OUT_Y_SIZE;
    uint8_t *v_plane = u_plane + OUT_UV_SIZE;

    uint8_t lut[1024];
    float dig_gain = 1.0f;
    float ev_scale = 0.5f;
    float r_gain = 1.45f, b_gain = 1.45f;
    build_tone_lut(lut, dig_gain);
    apply_sensor_ae(i2c_fd, sens, ev_scale);

    fprintf(stderr, "vegas-cam-stream: streaming %dx%d YU12 (%s) to %s\n",
            OUT_W, OUT_H, sens == SENS_OV50D ? "ov50d" : (is_grbg ? "grbg" : "rggb"), vdev);

    /* Kick off first frame into bufs[0] */
    int cur = 0;
    wr32(sv, 0x420, iovas[cur]);
    wr32(sv, 0x01C, 0xFFFFFFFF);
    wr32(sv, 0x134, 1);

    while (running) {
        for (int i = 0; i < 600 && running; i++) {
            if (rd32(sv, 0x01C) & 0x408) break;
            usleep(300);
        }
        wr32(sv, 0x134, 0);
        if (!running) break;

        uint8_t *ready_buf = bufs[cur];
        cur ^= 1;
        /* Immediately start DMA for the NEXT frame into the other buffer while CPU processes ready_buf */
        wr32(sv, 0x420, iovas[cur]);
        wr32(sv, 0x01C, 0xFFFFFFFF);
        wr32(sv, 0x134, 1);

        int rg_fp = (int)(r_gain * 256.0f + 0.5f);
        int bg_fp = (int)(b_gain * 256.0f + 0.5f);

        float zoom = read_zoom();
        int crop_w = ((int)(g_src_w / zoom)) & ~1;
        int crop_h = ((int)(g_src_h / zoom)) & ~1;
        if (crop_w < 256) crop_w = 256;
        if (crop_h < 256) crop_h = 256;
        int off_x = ((g_src_w - crop_w) >> 1) & ~1;
        int off_y = ((g_src_h - crop_h) >> 1) & ~1;

        pthread_t th[NTHREADS];
        struct prev_task pt[NTHREADS];
        for (int i = 0; i < NTHREADS; i++) {
            pt[i] = (struct prev_task){
                .y_start = (SAMPLE_H * i) / NTHREADS,
                .y_end = (SAMPLE_H * (i + 1)) / NTHREADS,
                .buf = ready_buf,
                .y_plane = y_plane, .u_plane = u_plane, .v_plane = v_plane,
                .lut = lut, .is_grbg = is_grbg, .rg_fp = rg_fp, .bg_fp = bg_fp,
                .crop_w = crop_w, .crop_h = crop_h, .off_x = off_x, .off_y = off_y,
            };
            if (i < NTHREADS - 1) pthread_create(&th[i], NULL, prev_worker, &pt[i]);
        }
        prev_worker(&pt[NTHREADS - 1]);
        for (int i = 0; i < NTHREADS - 1; i++) pthread_join(th[i], NULL);

        uint64_t sum_r = 0, sum_g = 0, sum_b = 0;
        uint64_t hi_r = 0, hi_g = 0, hi_b = 0, ae_sum = 0;
        uint32_t wb_cnt = 0, hi_cnt = 0, ae_cnt = 0, clip_cnt = 0, tot_cnt = 0;
        for (int i = 0; i < NTHREADS; i++) {
            sum_r += pt[i].sum_r; sum_g += pt[i].sum_g; sum_b += pt[i].sum_b;
            hi_r += pt[i].hi_r; hi_g += pt[i].hi_g; hi_b += pt[i].hi_b;
            ae_sum += pt[i].ae_sum;
            wb_cnt += pt[i].wb_cnt; hi_cnt += pt[i].hi_cnt; ae_cnt += pt[i].ae_cnt;
            clip_cnt += pt[i].clip_cnt; tot_cnt += pt[i].tot_cnt;
        }

        float warm_r = (sens == SENS_OV08D) ? 1.04f : (sens == SENS_OV50D ? 1.10f : 1.21f);
        float warm_b = (sens == SENS_OV08D) ? 0.97f : (sens == SENS_OV50D ? 0.96f : 0.92f);
        if (hi_cnt > 120) {
            float tr = ((float)hi_g / (float)hi_r) * warm_r;
            float tb = ((float)hi_g / (float)hi_b) * warm_b;
            if (tr < 1.05f) tr = 1.05f; else if (tr > 2.7f) tr = 2.7f;
            if (tb < 0.85f) tb = 0.85f; else if (tb > 2.5f) tb = 2.5f;
            r_gain = r_gain * 0.70f + tr * 0.30f;
            b_gain = b_gain * 0.70f + tb * 0.30f;
        } else if (wb_cnt > 50) {
            float tr = ((float)sum_g / (float)sum_r) * warm_r;
            float tb = ((float)sum_g / (float)sum_b) * warm_b;
            if (tr < 1.10f) tr = 1.10f; else if (tr > 2.7f) tr = 2.7f;
            if (tb < 0.85f) tb = 0.85f; else if (tb > 2.5f) tb = 2.5f;
            r_gain = r_gain * 0.80f + tr * 0.20f;
            b_gain = b_gain * 0.80f + tb * 0.20f;
        }

        if (ae_cnt > 50) {
            float center_g = (float)ae_sum / (float)ae_cnt;
            float clip_frac = tot_cnt ? ((float)clip_cnt / (float)tot_cnt) : 0.0f;
            float target = (clip_frac > 0.06f) ? 210.0f : (sens == SENS_OV50D ? 290.0f : 350.0f);
            float ratio = target / (center_g > 2.0f ? center_g : 2.0f);
            if (ratio > 1.50f) ratio = 1.50f;
            if (ratio < 0.55f) ratio = 0.55f;
            if (fabsf(ratio - 1.0f) > 0.06f) {
                ev_scale *= (1.0f + (ratio - 1.0f) * 0.55f);
                if (ev_scale < 0.004f) ev_scale = 0.004f;
                float ev_max = sens == SENS_OV50D ? 70.0f : 35.0f;
                if (ev_scale > ev_max) ev_scale = ev_max;
                apply_sensor_ae(i2c_fd, sens, ev_scale);
                float new_dg = sens == SENS_OV50D
                    ? (ev_scale >= ev_max * 0.999f && ratio > 1.0f ? (target / (center_g > 2.0f ? center_g : 2.0f) > 3.0f ? 3.0f : target / (center_g > 2.0f ? center_g : 2.0f)) : 1.0f)
                    : (ev_scale > 25.0f ? 1.0f + (ev_scale - 25.0f) * 0.1f : 1.0f);
                if (fabsf(new_dg - dig_gain) > 0.05f) {
                    dig_gain = new_dg;
                    build_tone_lut(lut, dig_gain);
                }
            }
        }

        if (snap_req) {
            snap_req = 0;
            /* the Main camera averages a burst; /run/vegas-cam-single turns that off */
            uint16_t *merged = NULL;
            if (sens == SENS_OV50D && access("/run/vegas-cam-single", F_OK) != 0)
                merged = merge_burst(ready_buf, sv, bufs, iovas, &cur);
            save_fullres_snap(ready_buf, merged, is_grbg, rg_fp, bg_fp, lut, zoom);
            free(merged);
        }

        static uint8_t prev_u[OUT_UV_SIZE], prev_v[OUT_UV_SIZE];
        smooth_chroma(u_plane, prev_u);
        smooth_chroma(v_plane, prev_v);

        if (write(vfd, yuv, OUT_SIZE) < 0 && errno != EAGAIN) {
            perror("write v4l2");
            break;
        }
    }

    wr32(sv, 0x134, 0);
    free(yuv);
    if (i2c_fd >= 0) close(i2c_fd);
    close(vfd);
    munmap(bufs[0], BUF_MAP_SZ);
    munmap(bufs[1], BUF_MAP_SZ);
    munmap((void *)sv, 0x1000);
    close(buf_fd);
    close(mem_fd);
    return 0;
}
