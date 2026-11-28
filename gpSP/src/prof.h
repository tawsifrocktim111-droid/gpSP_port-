#ifndef GPSP_PROF_H
#define GPSP_PROF_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef GPSP_PROFILE

/*
 * Lightweight frame profiler for gpsp_exp on FPDoom.
 *
 * Timings use sys_timer_ms() (uint32_t milliseconds). All accumulators are
 * uint32_t; no floating point in the hot path. Report is printed every 60
 * frames.
 *
 * Metrics (average ms per frame over the report window):
 *  - total/frame: prof_frame_begin/end around the whole main-loop iteration.
 *  - cpu:        execute_arm_translate/execute_arm call in gpsp_fp.c.
 *  - video:      render_scanline/update_scanline work in video.cc, nested inside
 *                cpu emulation. cpu_only = cpu - video (clamped to 0).
 *  - scale:      scr_update() scaling/blit from GBA 240x160 buffer to LCD
 *                framebuffer, only on rendered (non-skipped) frames.
 *  - wait:       sys_wait_refresh() calls, only on rendered frames.
 *  - present:    sys_start_refresh() call, only on rendered frames.
 *  - swap:       ROM page swap/file reads in gba_memory.c (nested inside cpu).
 *
 * Nested timings are not double-counted in cpu_only; video and swap are
 * reported separately and also occur during cpu time. Skipped frames are
 * counted in cnt_skip and still contribute frame/cpu/video/swap time.
 */
void prof_reset(void);
void prof_frame_begin(void);
void prof_frame_end(int skipped);
void prof_cpu_begin(void);
void prof_cpu_end(void);
void prof_video_begin(void);
void prof_video_end(void);
void prof_scale_begin(void);
void prof_scale_end(void);
void prof_wait_begin(void);
void prof_wait_end(void);
void prof_present_begin(void);
void prof_present_end(void);
void prof_swap_begin(void);
void prof_swap_end(u32 bytes);
void prof_dynarec_flush_rom(int full);
void prof_dynarec_flush_ram(int full);
void prof_dynarec_block(int thumb);
void prof_report_if_due(void);

#else

#define prof_reset() ((void)0)
#define prof_frame_begin() ((void)0)
#define prof_frame_end(x) ((void)(x))
#define prof_cpu_begin() ((void)0)
#define prof_cpu_end() ((void)0)
#define prof_video_begin() ((void)0)
#define prof_video_end() ((void)0)
#define prof_scale_begin() ((void)0)
#define prof_scale_end() ((void)0)
#define prof_wait_begin() ((void)0)
#define prof_wait_end() ((void)0)
#define prof_present_begin() ((void)0)
#define prof_present_end() ((void)0)
#define prof_swap_begin() ((void)0)
#define prof_swap_end(x) ((void)(x))
#define prof_dynarec_flush_rom(x) ((void)(x))
#define prof_dynarec_flush_ram(x) ((void)(x))
#define prof_dynarec_block(x) ((void)(x))
#define prof_report_if_due() ((void)0)

#endif

#ifdef __cplusplus
}
#endif

#endif