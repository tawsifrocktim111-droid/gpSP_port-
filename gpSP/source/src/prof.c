#ifdef GPSP_PROFILE

#include <stdio.h>
#include "prof.h"
#include "syscode.h"

#define PROF_REPORT_INTERVAL 60
#define PROF_MEM_SAMPLE_MASK 1023u /* sample every 1024th access */

static u32 acc_frame, acc_cpu, acc_video, acc_scale, acc_wait, acc_present, acc_swap;
static u32 acc_swap_bytes;
static u32 cnt_frames, cnt_skip, cnt_swap;
static u32 cnt_drc_rom_flush, cnt_drc_ram_flush, cnt_drc_rom_full, cnt_drc_ram_full;
static u32 cnt_drc_arm, cnt_drc_thumb;
static u32 t_frame, t_cpu, t_video, t_scale, t_wait, t_present, t_swap;

/* New counters */
static u32 acc_translate, acc_dispatch, acc_mem_r, acc_mem_w;
static u32 cnt_translate_arm, cnt_translate_thumb;
static u32 cnt_lookup_hit, cnt_lookup_miss;
static u32 cnt_dispatch;
static u32 cnt_mem_r, cnt_mem_w, cnt_mem_r_sample, cnt_mem_w_sample;
static u32 t_translate, t_mem_r, t_mem_w;
static u32 frame_times[PROF_REPORT_INTERVAL];
static u32 cnt_wr_ewram, cnt_wr_iwram, cnt_wr_io, cnt_wr_pal, cnt_wr_vram, cnt_wr_oam, cnt_wr_other;

#ifdef HAVE_DYNAREC
extern u32 ram_flush_cnt[4];
extern u32 ram_flush_used[4];
extern u32 ram_flush_smc_same;
extern u32 smc_sel_hits;
extern u32 smc_sel_scan_halfwords;
extern u32 smc_sel_tags_cleared;
extern u32 smc_sel_tags_leaked;
extern u32 ram_exit_tramp_count;
extern u32 ram_bytes_translated_window;
extern u32 ram_bytes_translated_since_flush;
extern u32 ram_ext_nonram_exits;
extern u32 ram_idle_ext_exits;
extern u32 smc_slot_reuse;
extern u32 smc_slot_fit_fail;
extern u32 smc_slot_bytes_reused;
#ifdef GPSP_EXEC
extern u32 ex_translated_blocks, ex_translated_bytes;
extern u32 ex_win_blocks, ex_win_entered, ex_win_bytes;
extern u32 ex_demand, ex_eager;
#ifdef LAZY_ROM_EXITS
extern u32 lazy_patched, lazy_skipped, lazy_calls, lazy_gen;
#endif
extern u32 ex_entered[16];
extern u16 ex_block_bytes[512];
#endif
#ifdef ROM_HOT_KEEP
extern u32 rom_hot_kept, rom_hot_dropped;
#endif
#ifdef ROM_PREFETCH
extern u32 rom_prefetch_hits, rom_prefetch_miss;
#endif
#ifdef GPSP_RETRANS
extern u32 rt_rom_retrans_blocks, rt_rom_retrans_bytes, rt_rom_total_blocks, rt_rom_total_bytes;
extern u32 rt_ram_retrans_blocks, rt_ram_retrans_bytes, rt_ram_total_blocks, rt_ram_total_bytes;
extern u32 rt_rom_flushes;
#endif
void prof_ram_flush_window_reset(void);
u32 prof_get_romhw(void);
u32 prof_get_rom_cache_preflush(void);
u32 prof_get_ram_cache_use(void);
#endif

static void sort_u32(u32 *a, u32 n)
{
  u32 i, j;
  for (i = 1; i < n; i++) {
    u32 v = a[i];
    j = i;
    while (j > 0 && a[j - 1] > v) { a[j] = a[j - 1]; j--; }
    a[j] = v;
  }
}

void prof_reset(void)
{
  acc_frame = acc_cpu = acc_video = acc_scale = acc_wait = acc_present = acc_swap = 0;
  acc_swap_bytes = 0;
  cnt_frames = cnt_skip = cnt_swap = 0;
  cnt_drc_rom_flush = cnt_drc_ram_flush = cnt_drc_rom_full = cnt_drc_ram_full = 0;
  cnt_drc_arm = cnt_drc_thumb = 0;
  t_frame = t_cpu = t_video = t_scale = t_wait = t_present = t_swap = 0;
  acc_translate = acc_dispatch = acc_mem_r = acc_mem_w = 0;
  cnt_translate_arm = cnt_translate_thumb = 0;
  cnt_lookup_hit = cnt_lookup_miss = 0;
  cnt_dispatch = 0;
  cnt_mem_r = cnt_mem_w = cnt_mem_r_sample = cnt_mem_w_sample = 0;
  t_translate = t_mem_r = t_mem_w = 0;
  cnt_wr_ewram = cnt_wr_iwram = cnt_wr_io = cnt_wr_pal = cnt_wr_vram = cnt_wr_oam = cnt_wr_other = 0;
#ifdef HAVE_DYNAREC
  {
    int i;
    for (i = 0; i < 4; i++) { ram_flush_cnt[i] = 0; ram_flush_used[i] = 0; }
  }
  ram_flush_smc_same = 0;
  smc_sel_hits = 0;
  smc_sel_scan_halfwords = 0;
  smc_sel_tags_cleared = 0;
  smc_sel_tags_leaked = 0;
  ram_exit_tramp_count = 0;
  ram_bytes_translated_window = 0;
  ram_ext_nonram_exits = 0;
  ram_idle_ext_exits = 0;
  smc_slot_reuse = 0;
  smc_slot_fit_fail = 0;
  smc_slot_bytes_reused = 0;
#ifdef GPSP_RETRANS
  rt_rom_retrans_blocks = rt_rom_retrans_bytes = rt_rom_total_blocks = rt_rom_total_bytes = 0;
  rt_ram_retrans_blocks = rt_ram_retrans_bytes = rt_ram_total_blocks = rt_ram_total_bytes = 0;
  rt_rom_flushes = 0;
#endif
#ifdef GPSP_EXEC
  ex_translated_blocks = ex_translated_bytes = 0;
  ex_win_blocks = ex_win_entered = ex_win_bytes = 0;
  ex_demand = ex_eager = 0;
#ifdef LAZY_ROM_EXITS
  lazy_patched = lazy_skipped = lazy_calls = 0;
#endif
#endif
  prof_ram_flush_window_reset();
#endif
}

void prof_frame_begin(void) { t_frame = sys_timer_ms(); }
void prof_frame_end(int skipped)
{
  u32 now = sys_timer_ms();
  u32 dt = now - t_frame;
  if (cnt_frames < PROF_REPORT_INTERVAL) frame_times[cnt_frames] = dt;
  acc_frame += dt;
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

/* New instrumentation */
void prof_translate_begin(void) { t_translate = sys_timer_ms(); }
void prof_translate_end(int thumb)
{
  acc_translate += sys_timer_ms() - t_translate;
  if (thumb) cnt_translate_thumb++;
  else cnt_translate_arm++;
}

void prof_lookup(int hit)
{
  if (hit) cnt_lookup_hit++;
  else cnt_lookup_miss++;
}

void prof_dispatch(void) { cnt_dispatch++; }

int prof_mem_read_sample_gate(void) { cnt_mem_r++; return (cnt_mem_r & PROF_MEM_SAMPLE_MASK) == 0; }
int prof_mem_write_sample_gate(void) { cnt_mem_w++; return (cnt_mem_w & PROF_MEM_SAMPLE_MASK) == 0; }

void prof_mem_read_sample_begin(void) { t_mem_r = sys_timer_ms(); }
void prof_mem_read_sample_end(void)
{
  acc_mem_r += sys_timer_ms() - t_mem_r;
  cnt_mem_r_sample++;
}

void prof_mem_write_sample_begin(void) { t_mem_w = sys_timer_ms(); }
void prof_mem_write_sample_end(void)
{
  acc_mem_w += sys_timer_ms() - t_mem_w;
  cnt_mem_w_sample++;
}

void prof_mem_write_region(u32 region)
{
  switch (region) {
    case 0x02: cnt_wr_ewram++; break;
    case 0x03: cnt_wr_iwram++; break;
    case 0x04: cnt_wr_io++; break;
    case 0x05: cnt_wr_pal++; break;
    case 0x06: cnt_wr_vram++; break;
    case 0x07: cnt_wr_oam++; break;
    default: cnt_wr_other++; break;
  }
}

void prof_report_if_due(void)
{
  u32 n, cpu_only, i;
  u32 ft_min, ft_max, ft_avg, ft_med, ft_p95;
  u32 sorted[PROF_REPORT_INTERVAL];
  if (cnt_frames < PROF_REPORT_INTERVAL) return;
  n = cnt_frames;
  cpu_only = acc_cpu > acc_video ? acc_cpu - acc_video : 0;

  for (i = 0; i < n && i < PROF_REPORT_INTERVAL; i++) sorted[i] = frame_times[i];
  sort_u32(sorted, n);
  ft_min = sorted[0];
  ft_max = sorted[n - 1];
  ft_avg = acc_frame / n;
  ft_med = (n & 1) ? sorted[n / 2] : (sorted[n / 2 - 1] + sorted[n / 2]) / 2;
  ft_p95 = sorted[(n * 95) / 100];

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

  printf("PROF2 ft_min=%lu ft_avg=%lu ft_med=%lu ft_p95=%lu ft_max=%lu xlate_ms=%lu xlate_arm=%lu xlate_thumb=%lu lookup_hit=%lu lookup_miss=%lu dispatch=%lu\n",
         (unsigned long)ft_min, (unsigned long)ft_avg, (unsigned long)ft_med,
         (unsigned long)ft_p95, (unsigned long)ft_max,
         (unsigned long)acc_translate,
         (unsigned long)cnt_translate_arm, (unsigned long)cnt_translate_thumb,
         (unsigned long)cnt_lookup_hit, (unsigned long)cnt_lookup_miss,
         (unsigned long)cnt_dispatch);

  printf("PROF3 mem_r=%lu mem_w=%lu mem_r_samp=%lu mem_w_samp=%lu mem_r_ms=%lu mem_w_ms=%lu\n",
         (unsigned long)cnt_mem_r, (unsigned long)cnt_mem_w,
         (unsigned long)cnt_mem_r_sample, (unsigned long)cnt_mem_w_sample,
         (unsigned long)acc_mem_r, (unsigned long)acc_mem_w);

  printf("PROF4 wr_ewram=%lu wr_iwram=%lu wr_io=%lu wr_pal=%lu wr_vram=%lu wr_oam=%lu wr_other=%lu\n",
         (unsigned long)cnt_wr_ewram, (unsigned long)cnt_wr_iwram,
         (unsigned long)cnt_wr_io, (unsigned long)cnt_wr_pal,
         (unsigned long)cnt_wr_vram, (unsigned long)cnt_wr_oam,
         (unsigned long)cnt_wr_other);

#ifdef HAVE_DYNAREC
  printf("PROF_RAMFLUSH ovf=%lu/%lu store=%lu/%lu same=%lu alert=%lu/%lu other=%lu/%lu romhw=%lu rompf=%lu ramuse=%lu sel=%lu scan=%lu clr=%lu leak=%lu tramp=%lu ramxlate=%lu/%lu extnr=%lu idlext=%lu reuse=%lu refail=%lu rebytes=%lu\n",
    (unsigned long)ram_flush_cnt[0], (unsigned long)(ram_flush_cnt[0]?ram_flush_used[0]/ram_flush_cnt[0]:0),
    (unsigned long)ram_flush_cnt[1], (unsigned long)(ram_flush_cnt[1]?ram_flush_used[1]/ram_flush_cnt[1]:0),
    (unsigned long)ram_flush_smc_same,
    (unsigned long)ram_flush_cnt[2], (unsigned long)(ram_flush_cnt[2]?ram_flush_used[2]/ram_flush_cnt[2]:0),
    (unsigned long)ram_flush_cnt[3], (unsigned long)(ram_flush_cnt[3]?ram_flush_used[3]/ram_flush_cnt[3]:0),
    (unsigned long)prof_get_romhw(), (unsigned long)prof_get_rom_cache_preflush(), (unsigned long)prof_get_ram_cache_use(),
    (unsigned long)smc_sel_hits, (unsigned long)smc_sel_scan_halfwords,
    (unsigned long)smc_sel_tags_cleared, (unsigned long)smc_sel_tags_leaked,
    (unsigned long)ram_exit_tramp_count,
    (unsigned long)ram_bytes_translated_window, (unsigned long)ram_bytes_translated_since_flush,
    (unsigned long)ram_ext_nonram_exits, (unsigned long)ram_idle_ext_exits,
    (unsigned long)smc_slot_reuse, (unsigned long)smc_slot_fit_fail, (unsigned long)smc_slot_bytes_reused);
#ifdef GPSP_RETRANS
  printf("PROF_RETRANS rom_rb=%lu rb_bytes=%lu tb=%lu tb_bytes=%lu flushes=%lu ram_rb=%lu rb_bytes=%lu tb=%lu tb_bytes=%lu\n",
    (unsigned long)rt_rom_retrans_blocks, (unsigned long)rt_rom_retrans_bytes,
    (unsigned long)rt_rom_total_blocks, (unsigned long)rt_rom_total_bytes,
    (unsigned long)rt_rom_flushes,
    (unsigned long)rt_ram_retrans_blocks, (unsigned long)rt_ram_retrans_bytes,
    (unsigned long)rt_ram_total_blocks, (unsigned long)rt_ram_total_bytes);
#endif
#ifdef ROM_PREFETCH
  printf("PROF_PREFETCH hits=%lu miss=%lu\n", (unsigned long)rom_prefetch_hits, (unsigned long)rom_prefetch_miss);
#endif

#ifdef ROM_HOT_KEEP
  printf("PROF_HOT kept=%lu dropped=%lu\n", (unsigned long)rom_hot_kept, (unsigned long)rom_hot_dropped);
#endif

#ifdef GPSP_EXEC
  {
    u32 ratio = ex_win_blocks ? (ex_win_entered * 100) / ex_win_blocks : 0;
    printf("PROF_EXEC win_blocks=%lu win_entered=%lu win_bytes=%lu ratio=%lu%% demand=%lu eager=%lu\n",
      (unsigned long)ex_win_blocks, (unsigned long)ex_win_entered,
      (unsigned long)ex_win_bytes, (unsigned long)ratio,
      (unsigned long)ex_demand, (unsigned long)ex_eager);
  }
#endif

#ifdef LAZY_ROM_EXITS
  printf("PROF_LAZY calls=%lu patched=%lu skipped=%lu gen=%lu\n",
    (unsigned long)lazy_calls, (unsigned long)lazy_patched,
    (unsigned long)lazy_skipped, (unsigned long)lazy_gen);
#endif
#endif

  prof_reset();
}

#endif
