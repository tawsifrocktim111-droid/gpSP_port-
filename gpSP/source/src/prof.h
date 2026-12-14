#ifndef GPSP_PROF_H
#define GPSP_PROF_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef GPSP_PROFILE

/*
 * Lightweight frame profiler for gpSP on FPDoom.
 * Timings use sys_timer_ms() (uint32_t milliseconds), no FP in hot path.
 * Report is printed every 60 frames. Frame-time min/avg/median/p95/max are
 * over the report window. Nested timings: video/swap/translate/lookup/dispatch
 * occur inside cpu; cpu_only = cpu - video (clamped to 0).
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

/* New instrumentation */
void prof_translate_begin(void);
void prof_translate_end(int thumb);
void prof_lookup(int hit);
void prof_dispatch(void);
int prof_mem_read_sample_gate(void);  /* increments count, returns 1 every 1024th */
int prof_mem_write_sample_gate(void);
void prof_mem_read_sample_begin(void);
void prof_mem_read_sample_end(void);
void prof_mem_write_sample_begin(void);
void prof_mem_write_sample_end(void);
void prof_mem_write_region(u32 region);
void prof_ram_flush_window_reset(void);
void prof_smc_selective(u32 scan_halfwords, u32 tags_cleared, u32 leaked);
void prof_ram_exit_tramp(void);
void prof_check_lookup_ptr(u32 pc, u8 *ptr);  /* halts on out-of-cache pointer */
void prof_tramp_trace(u32 pc, u8 *ptr);       /* first 32 + every 4096th RAM exit */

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
#define prof_translate_begin() ((void)0)
#define prof_translate_end(x) ((void)(x))
#define prof_lookup(x) ((void)(x))
#define prof_dispatch() ((void)0)
#define prof_mem_read_sample_gate() (0)
#define prof_mem_write_sample_gate() (0)
#define prof_mem_read_sample_begin() ((void)0)
#define prof_mem_read_sample_end() ((void)0)
#define prof_mem_write_sample_begin() ((void)0)
#define prof_mem_write_sample_end() ((void)0)
#define prof_mem_write_region(x) ((void)(x))
#define prof_ram_flush_window_reset() ((void)0)
#define prof_smc_selective(a,b,c) ((void)0)
#define prof_ram_exit_tramp() ((void)0)
#define prof_check_lookup_ptr(pc,ptr) ((void)0)
#define prof_tramp_trace(pc,ptr) ((void)0)
#define prof_report_if_due() ((void)0)

#endif

#ifdef __cplusplus
}
#endif

#endif
