#include <string.h>
#include "syscode.h"

enum {
	KEY_A = 1, KEY_B, KEY_L, KEY_R, KEY_SELECT, KEY_START,
	KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT,
	KEY_RESET = 16, KEY_EXIT, KEY_SAVE
};

#define X(num, name) KEYPAD_##name = num,
enum { KEYPAD_ENUM(X) };
#undef X

void keytrn_init(void) {
	uint8_t keymap[64], rkeymap[64];
	static const uint8_t keys[] = {
#define KEY(name, val) KEYPAD_##name, val,
		KEY(LSOFT, KEY_SELECT)
		KEY(RSOFT, KEY_START)

		KEY(UP, KEY_UP)
		KEY(LEFT, KEY_LEFT)
		KEY(RIGHT, KEY_RIGHT)
		KEY(DOWN, KEY_DOWN)

		KEY(2, KEY_UP)
		KEY(4, KEY_LEFT)
		KEY(6, KEY_RIGHT)
		KEY(5, KEY_DOWN)

		KEY(1, KEY_L)
		KEY(3, KEY_R)

		KEY(CENTER, KEY_B)
		KEY(DIAL, KEY_A)

		KEY(7, KEY_A)
		KEY(8, KEY_B)
		KEY(9, KEY_A)

		KEY(STAR, KEY_A)
		KEY(0, KEY_B)
		KEY(HASH, KEY_A)
	};
	static const uint8_t keys_power[] = {
		KEY(LSOFT, KEY_START)
		KEY(DIAL, KEY_EXIT)
		KEY(UP, KEY_RESET)
		KEY(DOWN, KEY_EXIT)
		KEY(LEFT, KEY_SELECT)
		KEY(RIGHT, KEY_START)
		KEY(CENTER, KEY_B)
		KEY(0, KEY_SAVE)
#undef KEY
	};
	int i, flags = sys_getkeymap(keymap);
	(void)flags;

#define FILL_RKEYMAP(keys) \
	memset(rkeymap, 0, sizeof(rkeymap)); \
	for (i = 0; i < (int)sizeof(keys); i += 2) \
		rkeymap[keys[i]] = keys[i + 1];

	FILL_RKEYMAP(keys)

#define FILL_KEYTRN(j) \
	for (i = 0; i < 64; i++) { \
		unsigned a = keymap[i]; \
		sys_data.keytrn[j][i] = a < 64 ? rkeymap[a] : 0; \
	}

	FILL_KEYTRN(0)
	FILL_RKEYMAP(keys_power)
	FILL_KEYTRN(1)
#undef FILL_RKEYMAP
#undef FILL_KEYTRN
}
