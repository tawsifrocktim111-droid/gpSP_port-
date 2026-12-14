#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "syscode.h"
#include "common.h"
#include "prof.h"
#include "src/gba_memory.h"

extern u8 open_gba_bios_rom[1024*16];
extern u16 *gba_screen_pixels;
extern void scr_update(const uint16_t *src);

u32 skip_next_frame = 0;
int dynarec_enable = 0;
boot_mode selected_boot_mode = boot_game;
int sprite_limit = 0;
u32 netplay_num_clients = 1;
u32 netplay_client_id = 0;
u32 idle_loop_target_pc = 0xFFFFFFFF;
u32 translation_gate_target_pc[MAX_TRANSLATION_GATES];
u32 translation_gate_targets = 0;

static int app_quit = 0;
uint16_t *framebuf;
static uint32_t keypad_state;
static unsigned key_timer[2];
static unsigned key_flags;
static const char *rom_path;

extern void retro_set_input_state(retro_input_state_t cb);

void set_fastforward_override(bool fastforward) { (void)fastforward; }
void netpacket_send(uint16_t client_id, const void *buf, size_t len) { (void)client_id; (void)buf; (void)len; }
void netpacket_poll_receive(void) {}

__attribute__((used)) unsigned int __bswapsi2(unsigned int x) {
	return ((x & 0xff000000u) >> 24) | ((x & 0x00ff0000u) >> 8) |
	       ((x & 0x0000ff00u) << 8) | ((x & 0x000000ffu) << 24);
}

static int16_t fp_input_cb(unsigned port, unsigned device, unsigned index, unsigned id) {
	(void)port; (void)device; (void)index;
	switch (id) {
	case RETRO_DEVICE_ID_JOYPAD_A: return (keypad_state & BUTTON_A) ? 1 : 0;
	case RETRO_DEVICE_ID_JOYPAD_B: return (keypad_state & BUTTON_B) ? 1 : 0;
	case RETRO_DEVICE_ID_JOYPAD_L: return (keypad_state & BUTTON_L) ? 1 : 0;
	case RETRO_DEVICE_ID_JOYPAD_R: return (keypad_state & BUTTON_R) ? 1 : 0;
	case RETRO_DEVICE_ID_JOYPAD_UP: return (keypad_state & BUTTON_UP) ? 1 : 0;
	case RETRO_DEVICE_ID_JOYPAD_DOWN: return (keypad_state & BUTTON_DOWN) ? 1 : 0;
	case RETRO_DEVICE_ID_JOYPAD_LEFT: return (keypad_state & BUTTON_LEFT) ? 1 : 0;
	case RETRO_DEVICE_ID_JOYPAD_RIGHT: return (keypad_state & BUTTON_RIGHT) ? 1 : 0;
	case RETRO_DEVICE_ID_JOYPAD_START: return (keypad_state & BUTTON_START) ? 1 : 0;
	case RETRO_DEVICE_ID_JOYPAD_SELECT: return (keypad_state & BUTTON_SELECT) ? 1 : 0;
	default: return 0;
	}
}

/* Output mode selection, same scheme as snes9x_16bit:
 *   --scaler 0   240x160  1:1
 *   --scaler 49  320x160  wide (4/3 horizontal)
 *   --scaler 149 320x160  wide (4/3 horizontal), crop flag ignored
 *   --scaler 3   320x213  uniform 4/3 (correct 3:2 aspect)
 *   default      320x240  full screen (4/3 x 3/2)
 * A portrait panel uses 240x320 (2x vertical) instead.
 */
void lcd_appinit(void) {
	struct sys_display *disp = &sys_data.display;
	int w = disp->w1, h = disp->h1;
	int scaler = sys_data.scaler - 1;
	unsigned wide = 0;
	int mode;

	if (h > w) h = w;
	if (h <= 68) {
		fprintf(stderr, "!!! unsupported resolution (%dx%d)\n", disp->w1, disp->h1);
		exit(1);
	}
	if (scaler >= 99) scaler -= 100;	/* crop flag */
	if (scaler >= 49) wide = 1, scaler -= 50;

	if (wide) mode = 1;
	else if (scaler == 0) mode = 0;
	else if (scaler == 3) mode = 4;
	else mode = 0;				/* default: native 240x160 */
	if (disp->w1 < disp->h1) mode = 3;	/* portrait panel */

	switch (mode) {
	case 0: disp->w2 = 240; disp->h2 = 160; break;
	case 1: disp->w2 = 320; disp->h2 = 160; break;
	case 3: disp->w2 = 240; disp->h2 = 320; break;
	case 4: disp->w2 = 320; disp->h2 = 213; break;
	default: mode = 2; disp->w2 = 320; disp->h2 = 240; break;
	}
	sys_data.scaler = mode;
}

static void *framebuf_mem;

static void screen_init(void) {
	struct sys_display *disp = &sys_data.display;
	unsigned size = disp->w2 * disp->h2;
	unsigned alloc_size = size;
#ifdef FB_ALIAS
	if (sys_data.scaler == 0) alloc_size = disp->w2 * (disp->h2 + 1); /* +1 row for vcount==160 write */
#endif
	uint8_t *p = malloc(alloc_size * sizeof(uint16_t) + 32);
	if (!p) { fprintf(stderr, "!!! malloc framebuf failed\n"); exit(1); }
	framebuf_mem = p;
	p = (uint8_t*)(((uintptr_t)p + 31) & ~(uintptr_t)31);
	framebuf = (uint16_t*)p;
	memset(framebuf, 0, alloc_size * sizeof(uint16_t));
	sys_framebuffer(framebuf); /* LCD programmed with disp->w2/h2 only */
	sys_start();
}

enum {
	KEY_A = 1, KEY_B, KEY_L, KEY_R, KEY_SELECT, KEY_START,
	KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,
	KEY_RESET = 16, KEY_EXIT, KEY_SAVE
};

#define X(num, name) KEYPAD_##name = num,
enum { KEYPAD_ENUM(X) };
#undef X

static void save_backup(const char *rom);
static void load_backup(const char *rom);
static void save_state_file(const char *rom);

static void poll_input(void) {
	int key, event;
	for (;;) {
		event = sys_event(&key);
		if (event == EVENT_KEYDOWN) {
			if (key >= KEY_RESET) {
				if (key == KEY_SAVE) {
					if (rom_path) {
#ifndef NO_SAVESTATE
					save_state_file(rom_path);
#endif
					save_backup(rom_path);
				}
				} else if ((key -= KEY_RESET) < 2) {
					key_flags |= 1 << key;
					key_timer[key] = sys_timer_ms();
				}
			} else switch (key) {
			case KEY_A: keypad_state |= BUTTON_A; break;
			case KEY_B: keypad_state |= BUTTON_B; break;
			case KEY_L: keypad_state |= BUTTON_L; break;
			case KEY_R: keypad_state |= BUTTON_R; break;
			case KEY_SELECT: keypad_state |= BUTTON_SELECT; break;
			case KEY_START: keypad_state |= BUTTON_START; break;
			case KEY_UP: keypad_state |= BUTTON_UP; break;
			case KEY_DOWN: keypad_state |= BUTTON_DOWN; break;
			case KEY_LEFT: keypad_state |= BUTTON_LEFT; break;
			case KEY_RIGHT: keypad_state |= BUTTON_RIGHT; break;
			}
		} else if (event == EVENT_KEYUP) {
			if (key >= KEY_RESET) {
				unsigned k2 = key - KEY_RESET;
				if (k2 < 2) key_flags &= ~(1 << k2);
			} else switch (key) {
			case KEY_A: keypad_state &= ~BUTTON_A; break;
			case KEY_B: keypad_state &= ~BUTTON_B; break;
			case KEY_L: keypad_state &= ~BUTTON_L; break;
			case KEY_R: keypad_state &= ~BUTTON_R; break;
			case KEY_SELECT: keypad_state &= ~BUTTON_SELECT; break;
			case KEY_START: keypad_state &= ~BUTTON_START; break;
			case KEY_UP: keypad_state &= ~BUTTON_UP; break;
			case KEY_DOWN: keypad_state &= ~BUTTON_DOWN; break;
			case KEY_LEFT: keypad_state &= ~BUTTON_LEFT; break;
			case KEY_RIGHT: keypad_state &= ~BUTTON_RIGHT; break;
			}
		} else if (event == EVENT_END) break;
		else if (event == EVENT_QUIT) { app_quit = 1; break; }
	}
	if (key_flags) {
		unsigned i, time = sys_timer_ms();
		for (i = 0; i < 2; i++) {
			if (key_flags >> i & 1)
			if (time - key_timer[i] > 1500) {
				key_flags &= ~(1 << i);
				if (i) app_quit = 1;
				else reset_gba();
			}
		}
	}
}

/* keymap in keytrn.c */
static void make_save_path(char *buf, unsigned size, const char *rom, const char *ext) {
	char *p;
	strncpy(buf, rom, size - 5);
	buf[size - 5] = 0;
	p = strrchr(buf, '.');
	if (p) strcpy(p, ext);
	else strncat(buf, ext, size - strlen(buf) - 1);
}

#ifdef GPSP_PROFILE
static u32 backup_sum(void) {
	u32 sum = 0;
	int i;
	for (i = 0; i < 0x20000; i++) sum = sum * 33 + gamepak_backup[i];
	return sum;
}
#endif

static void save_backup(const char *rom) {
	char sav[256];
	FILE *f;
	size_t n = 0;
	make_save_path(sav, sizeof(sav), rom, ".sav");
	f = fopen(sav, "wb");
	if (f) {
#ifdef GPSP_PROFILE
		u32 before = backup_sum();
#endif
		n = fwrite(gamepak_backup, 1, 0x20000, f);
		fclose(f);
#ifdef GPSP_PROFILE
		{
			FILE *v = fopen(sav, "rb");
			u8 tmp[4096];
			size_t vn = 0, rd;
			u32 after = 0;
			int i;
			if (v) {
				while ((rd = fread(tmp, 1, sizeof(tmp), v)) > 0) {
					vn += rd;
					for (i = 0; i < (int)rd; i++) after = after * 33 + tmp[i];
				}
				fclose(v);
			}
			printf("BACKUP: SAVE path=%s wrote=%u sum=%08lx readback=%u rsum=%08lx match=%d\n",
			       sav, (unsigned)n, (unsigned long)before, (unsigned)vn,
			       (unsigned long)after, after == before);
		}
#endif
	}
#ifdef GPSP_PROFILE
	if (!f) printf("BACKUP: SAVE fopen FAILED path=%s\n", sav);
#else
	(void)n;
#endif
}

static void load_backup(const char *rom) {
	char sav[256];
	FILE *f;
	size_t n = 0;
	int found = 0;
	make_save_path(sav, sizeof(sav), rom, ".sav");
	f = fopen(sav, "rb");
	if (!f) {
		make_save_path(sav, sizeof(sav), rom, ".srm");
		f = fopen(sav, "rb");
	}
	if (f) {
		found = 1;
		n = fread(gamepak_backup, 1, 0x20000, f);
		fclose(f);
	}
#ifdef GPSP_PROFILE
	printf("BACKUP: LOAD path=%s found=%d read=%u sum=%08lx\n",
	       sav, found, (unsigned)n, (unsigned long)backup_sum());
#else
	(void)n; (void)found;
#endif
}

#ifdef GPSP_STATE_BUF_STATIC
static u8 state_buf[GBA_STATE_MEM_SIZE];
#define init_state_buffer() ((void)0)

static void save_state_file(const char *rom) {
	char path[256];
	FILE *f;
	gba_save_state(state_buf);
	make_save_path(path, sizeof(path), rom, ".ss0");
	f = fopen(path, "wb");
	if (f) {
		fwrite(state_buf, 1, GBA_STATE_MEM_SIZE, f);
		fclose(f);
	}
}

static void load_state_file(const char *rom) {
	char path[256];
	FILE *f;
	make_save_path(path, sizeof(path), rom, ".ss0");
	f = fopen(path, "rb");
	if (f) {
		size_t n = fread(state_buf, 1, GBA_STATE_MEM_SIZE, f);
		fclose(f);
		if (n == GBA_STATE_MEM_SIZE)
			gba_load_state(state_buf);
	}
}
#else
/* Savestate buffer. Default: persistent alloc at startup before ROM buffers to
 * avoid heap fragmentation (reserves heap via gba_memory_set_state_buf_reserved).
 * GPSP_STATE_BUF_ONDEMAND: alloc/free per save/load to free 416KB for ROM/JIT
 * buffers; save/load may fail with precheck if heap is fragmented. */
struct gpsp_mchunk { struct gpsp_mchunk *prev; intptr_t size; };
struct gpsp_mfree { struct gpsp_mfree *next, *prev; };
extern struct gpsp_mfree *_mfree0;

static u8 *state_buf_ptr = NULL;

static int state_buf_can_alloc(size_t need)
{
	struct gpsp_mfree *f;
	size_t size = need;
	if (size < sizeof(struct gpsp_mfree))
		size = sizeof(struct gpsp_mfree);
	size += sizeof(struct gpsp_mchunk) + sizeof(void*) - 1;
	size &= -(size_t)sizeof(void*);
	for (f = _mfree0; f; f = f->next) {
		struct gpsp_mchunk *c = ((struct gpsp_mchunk*)f) - 1;
		if (c->size >= (intptr_t)size)
			return 1;
	}
	return 0;
}

#ifdef GPSP_STATE_BUF_ONDEMAND
static void init_state_buffer(void) {}

static void save_state_file(const char *rom) {
	char path[256];
	FILE *f;
	u8 *buf;
#ifdef STATE_BUF_FROM_ROMBUF
	buf = (u8*)gba_state_borrow_rombuf();
	if (!buf) {
#ifdef GPSP_PROFILE
		printf("STATE: no ROM buffer to borrow\n");
#endif
		return;
	}
#ifdef GPSP_PROFILE
	printf("STATE: SAVE borrow=%08lx\n", (unsigned long)buf);
#endif
#else
	if (!state_buf_can_alloc(GBA_STATE_MEM_SIZE)) {
		printf("STATE: save alloc precheck failed (%u bytes)\n", (unsigned)GBA_STATE_MEM_SIZE);
		return;
	}
	buf = (u8*)malloc(GBA_STATE_MEM_SIZE);
	if (!buf) { printf("STATE: save malloc failed\n"); return; }
#endif
	gba_save_state(buf);
#ifdef GPSP_PROFILE
	printf("STATE: SAVE serialized\n");
#endif
	make_save_path(path, sizeof(path), rom, ".ss0");
	f = fopen(path, "wb");
#ifdef GPSP_PROFILE
	printf("STATE: SAVE path=%s fopen=%lu\n", path, (unsigned long)(u32)f);
#endif
	if (f) {
		size_t w = fwrite(buf, 1, GBA_STATE_MEM_SIZE, f);
#ifdef GPSP_PROFILE
		printf("STATE: SAVE wrote=%lu/%lu\n", (unsigned long)w, (unsigned long)GBA_STATE_MEM_SIZE);
#endif
		fclose(f);
	}
#ifdef STATE_BUF_FROM_ROMBUF
	gba_state_return_rombuf(buf);
#else
	free(buf);
#endif
}

static void load_state_file(const char *rom) {
	char path[256];
	FILE *f;
	u8 *buf;
	size_t n;
#ifdef STATE_BUF_FROM_ROMBUF
	buf = (u8*)gba_state_borrow_rombuf();
	if (!buf) {
#ifdef GPSP_PROFILE
		printf("STATE: no ROM buffer to borrow\n");
#endif
		return;
	}
#ifdef GPSP_PROFILE
	printf("STATE: LOAD borrow=%08lx\n", (unsigned long)buf);
#endif
#else
	if (!state_buf_can_alloc(GBA_STATE_MEM_SIZE)) {
		printf("STATE: load alloc precheck failed (%u bytes)\n", (unsigned)GBA_STATE_MEM_SIZE);
		return;
	}
	buf = (u8*)malloc(GBA_STATE_MEM_SIZE);
	if (!buf) { printf("STATE: load malloc failed\n"); return; }
#endif
	make_save_path(path, sizeof(path), rom, ".ss0");
	f = fopen(path, "rb");
#ifdef GPSP_PROFILE
	printf("STATE: LOAD path=%s fopen=%lu\n", path, (unsigned long)(u32)f);
#endif
	if (f) {
		n = fread(buf, 1, GBA_STATE_MEM_SIZE, f);
		fclose(f);
#ifdef GPSP_PROFILE
		printf("STATE: LOAD read=%lu/%lu\n", (unsigned long)n, (unsigned long)GBA_STATE_MEM_SIZE);
#endif
		if (n == GBA_STATE_MEM_SIZE) {
			bool ok = gba_load_state(buf);
#ifdef GPSP_PROFILE
			printf("STATE: LOAD parsed=%lu\n", (unsigned long)ok);
#endif
		}
	}
#ifdef STATE_BUF_FROM_ROMBUF
	gba_state_return_rombuf(buf);
#else
	free(buf);
#endif
}
#else
static void init_state_buffer(void)
{
	if (state_buf_ptr)
		return;
	if (!state_buf_can_alloc(GBA_STATE_MEM_SIZE)) {
		printf("STATE: init alloc precheck failed (%u bytes)\n", (unsigned)GBA_STATE_MEM_SIZE);
		return;
	}
	state_buf_ptr = (u8*)malloc(GBA_STATE_MEM_SIZE);
	if (!state_buf_ptr)
		printf("STATE: init malloc failed\n");
	else {
		gba_memory_set_state_buf_reserved(GBA_STATE_MEM_SIZE);
		printf("STATE: buffer allocated (%u bytes)\n", (unsigned)GBA_STATE_MEM_SIZE);
	}
}

static void save_state_file(const char *rom) {
	char path[256];
	FILE *f;
	if (!state_buf_ptr) {
		printf("STATE: save buffer unavailable\n");
		return;
	}
	gba_save_state(state_buf_ptr);
	make_save_path(path, sizeof(path), rom, ".ss0");
	f = fopen(path, "wb");
	if (f) {
		fwrite(state_buf_ptr, 1, GBA_STATE_MEM_SIZE, f);
		fclose(f);
	}
}

static void load_state_file(const char *rom) {
	char path[256];
	FILE *f;
	size_t n;
	if (!state_buf_ptr) {
		printf("STATE: load buffer unavailable\n");
		return;
	}
	make_save_path(path, sizeof(path), rom, ".ss0");
	f = fopen(path, "rb");
	if (f) {
		n = fread(state_buf_ptr, 1, GBA_STATE_MEM_SIZE, f);
		fclose(f);
		if (n == GBA_STATE_MEM_SIZE)
			gba_load_state(state_buf_ptr);
	}
}
#endif
#endif

int main(int argc, char **argv) {
	struct retro_game_info info;
	const char *rom = NULL;
	int frameskip = 3;
	int skip_cnt = 0;
	int i;

	for (i = 0; i < argc; i++) {
		if (argv[i][0] == '-') {
			if (!strcmp(argv[i], "--frameskip") && i + 1 < argc) { frameskip = atoi(argv[++i]); }
			else if (!strcmp(argv[i], "--boot_bios")) { selected_boot_mode = boot_bios; }
		} else rom = argv[i];
	}
	if (!rom) {
		int j;
		printf("Usage: gpsp [--frameskip N] rom.gba\n");
		for (j = 0; j < argc; j++) printf("argv[%d]=%s\n", j, argv[j]);
		return 1;
	}
	rom_path = rom;

	init_state_buffer();
	init_gamepak_buffer();
	init_sound();

	/* lcd_appinit() already ran in sys_init() (part1), and its result
	 * was carried over in sys_data. Do not call it twice. */
	screen_init();

#ifdef FB_ALIAS
	if (sys_data.scaler == 0) {
		gba_screen_pixels = framebuf; /* direct render into LCD buffer (+1 row allocated) */
	} else
#endif
	{
		gba_screen_pixels = (u16*)malloc(GBA_SCREEN_BUFFER_SIZE);
		if (!gba_screen_pixels) { fprintf(stderr, "!!! gba_screen_pixels malloc failed\n"); return 1; }
		memset(gba_screen_pixels, 0, GBA_SCREEN_BUFFER_SIZE);
	}

	memcpy(bios_rom, open_gba_bios_rom, sizeof(bios_rom));

	memset(&info, 0, sizeof(info));
	info.path = rom;

	if (load_gamepak(&info, rom, FEAT_AUTODETECT, FEAT_AUTODETECT, SERIAL_MODE_AUTO) != 0) {
		fprintf(stderr, "!!! load_gamepak failed: %s\n", rom);
		return 1;
	}

	load_backup(rom);
	reset_gba();
	retro_set_input_state(fp_input_cb);
#ifndef NO_SAVESTATE
	load_state_file(rom);
#endif

	prof_reset();
	while (!app_quit) {
		prof_frame_begin();
		poll_input();
		update_input();

		if (frameskip > 0) {
			skip_next_frame = skip_cnt < frameskip;
			skip_cnt++;
			if (skip_cnt > frameskip) skip_cnt = 0;
		} else skip_next_frame = 0;

		clear_gamepak_stickybits();
#ifdef FB_ALIAS
		/* mode 0 direct-render: wait before CPU writes into framebuf */
		if (sys_data.scaler == 0 && !skip_next_frame) {
			prof_wait_begin();
			sys_wait_refresh();
			prof_wait_end();
		}
#endif
		prof_cpu_begin();
#ifdef HAVE_DYNAREC
		execute_arm_translate(execute_cycles);
#else
		execute_arm(execute_cycles);
#endif
		prof_cpu_end();

		rumble_frame_reset();

		if (!skip_next_frame) {
#ifdef FB_ALIAS
			if (sys_data.scaler != 0) {
				prof_wait_begin();
				sys_wait_refresh();
				prof_wait_end();
				prof_scale_begin();
				scr_update(gba_screen_pixels);
				prof_scale_end();
			}
			/* mode 0: no copy; already rendered into framebuf */
#else
			prof_wait_begin();
			sys_wait_refresh();
			prof_wait_end();
			prof_scale_begin();
			scr_update(gba_screen_pixels);
			prof_scale_end();
#endif
			prof_present_begin();
			sys_start_refresh();
			prof_present_end();
		}
		prof_frame_end(skip_next_frame);
		prof_report_if_due();
	}

	save_state_file(rom);
	save_backup(rom);
	return 0;
}
