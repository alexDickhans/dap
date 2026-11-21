#include "events.h"

#include <linux/input-event-codes.h>
#include <stdio.h>

static int fail;

static void expect(const char *what, enum dap_ui_event got, enum dap_ui_event want)
{
	if (got == want)
		return;
	fprintf(stderr, "%s: got %d want %d\n", what, got, want);
	fail = 1;
}

int main(void)
{
	expect("up press", dap_map_key(KEY_UP, 1), DAP_UI_SCROLL_UP);
	expect("up repeat", dap_map_key(KEY_UP, 2), DAP_UI_SCROLL_UP);
	expect("up release", dap_map_key(KEY_UP, 0), DAP_UI_NONE);
	expect("down press", dap_map_key(KEY_DOWN, 1), DAP_UI_SCROLL_DOWN);
	expect("enter", dap_map_key(KEY_ENTER, 1), DAP_UI_SELECT);
	expect("enter repeat", dap_map_key(KEY_ENTER, 2), DAP_UI_NONE);
	expect("esc", dap_map_key(KEY_ESC, 1), DAP_UI_MENU);
	expect("space", dap_map_key(KEY_SPACE, 1), DAP_UI_PLAY);
	expect("left", dap_map_key(KEY_LEFT, 1), DAP_UI_PREV);
	expect("right", dap_map_key(KEY_RIGHT, 1), DAP_UI_NEXT);
	expect("letter", dap_map_key(KEY_A, 1), DAP_UI_NONE);
	if (!dap_ui_event_line(DAP_UI_SCROLL_UP))
		fail = 1;
	if (fail) {
		fprintf(stderr, "map test failed\n");
		return 1;
	}
	return 0;
}
