#ifdef GPSP_PROFILE

#include <stdio.h>
#include "prof.h"
#include "syscode.h"

static u32 acc_frame, acc_cpu, acc_video, acc_scale, acc_wait, acc_present, acc_swap;
static u32 acc_swap_bytes;
static u32 cnt_frames, cnt_skip, cnt_swap;
static u32 cnt_drc_rom_flush, cnt_drc_ram_flush, cnt_drc_rom_full, cnt_drc_ram_full;
static u32 cnt_drc_arm, cnt_drc_thumb;
static u32 t_frame, t_cpu, t_video, t_scale, t_wait, t_present, t_swap;
static const u32 report_interval = 60;

void prof_reset(void)
{
  acc_frame = acc_cpu = acc_video = acc_scale = acc_wait = acc_present = acc_swap = 0;
  acc_swap_bytes = 0;
  cnt_frames = cnt_skip = cnt_swap = 0;
  cnt_drc_rom_flush = cnt_drc_ram_flush = cnt_drc_rom_full = cnt_drc_ram_full = 0;
  cnt_drc_arm = cnt_drc_thumb = 0;
  t_frame = t_cpu = t_video = t_scale = t_wait = t_present = t_swap = 0;
}

void prof_frame_begin(void) { t_frame = sys_timer_ms(); }
void prof_frame_end(int skipped)
{
  u32 now = sys_timer_ms();
  acc_frame += now - t_frame;
  cnt_frames++;
  if (skipped) cnt_skip++;
}

void prof_cpu_begin(void) { t_cpu = sys_timer_ms(); }
void prof_cpu_end(void) { acc_cpu += sys_timer_ms() - t_cpu; }

void prof_video_begin(void) { t_video = sys_timer_ms(); }
void prof_video_end(void) { acc_video += sys_timer_ms() - t_video; }

void prof_scale_begin(void) { t_scale = sys_timer_ms(); }
void prof_scale_end(void) { acc_scale += sys_timer_ms() - t_scale; }

void prof_wait_begin(void) { t_wait = sys_timer_ms(); }
void prof_wait_end(void) { acc_wait += sys_timer_ms() - t_wait; }

void prof_present_begin(void) { t_present = sys_timer_ms(); }
void prof_present_end(void) { acc_present += sys_timer_ms() - t_present; }

void prof_swap_begin(void) { t_swap = sys_timer_ms(); }
void prof_swap_end(u32 bytes)
{
  acc_swap += sys_timer_ms() - t_swap;
  acc_swap_bytes += bytes;
  cnt_swap++;
}

void prof_dynarec_flush_rom(int full)
{
  cnt_drc_rom_flush++;
  if (full) cnt_drc_rom_full++;
}

void prof_dynarec_flush_ram(int full)
{
  cnt_drc_ram_flush++;
  if (full) cnt_drc_ram_full++;
}

void prof_dynarec_block(int thumb)
{
  if (thumb) cnt_drc_thumb++;
  else cnt_drc_arm++;
}

void prof_report_if_due(void)
{
  u32 n;
  u32 cpu_only;
  if (cnt_frames < report_interval) return;
  n = cnt_frames;
  cpu_only = acc_cpu > acc_video ? acc_cpu - acc_video : 0;

  /*
   * All times are average ms per frame over n frames. cpu_only subtracts
   * video time nested inside cpu. swap is also nested inside cpu. scale/wait/
   * present are measured only on rendered frames but averaged over n frames.
   */
  printf("PROF n=%lu skip=%lu fps=%lu.%02lu frame=%lu.%02lu cpu=%lu.%02lu cpu_only=%lu.%02lu video=%lu.%02lu scale=%lu.%02lu wait=%lu.%02lu present=%lu.%02lu swap=%lu.%02lu swaps=%lu swapKB=%lu drcRF=%lu/%lu drcRA=%lu/%lu drcB=%lu/%lu\n",
         (unsigned long)n, (unsigned long)cnt_skip,
         (unsigned long)(acc_frame ? (1000UL * n / acc_frame) : 0),
         (unsigned long)(acc_frame ? ((100000UL * n / acc_frame) % 100) : 0),
         (unsigned long)(acc_frame / n), (unsigned long)((acc_frame % n) * 100 / n),
         (unsigned long)(acc_cpu / n), (unsigned long)((acc_cpu % n) * 100 / n),
         (unsigned long)(cpu_only / n), (unsigned long)((cpu_only % n) * 100 / n),
         (unsigned long)(acc_video / n), (unsigned long)((acc_video % n) * 100 / n),
         (unsigned long)(acc_scale / n), (unsigned long)((acc_scale % n) * 100 / n),
         (unsigned long)(acc_wait / n), (unsigned long)((acc_wait % n) * 100 / n),
         (unsigned long)(acc_present / n), (unsigned long)((acc_present % n) * 100 / n),
         (unsigned long)(acc_swap / n), (unsigned long)((acc_swap % n) * 100 / n),
         (unsigned long)cnt_swap, (unsigned long)(acc_swap_bytes / 1024),
         (unsigned long)cnt_drc_rom_full, (unsigned long)cnt_drc_rom_flush,
         (unsigned long)cnt_drc_ram_full, (unsigned long)cnt_drc_ram_flush,
         (unsigned long)cnt_drc_arm, (unsigned long)cnt_drc_thumb);

  prof_reset();
}

#endif