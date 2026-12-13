#include "events.h"

#include <linux/input-event-codes.h>
#include <stddef.h>

const char *dap_ui_event_line(enum dap_ui_event ev)
{
	switch (ev) {
	case DAP_UI_SCROLL_UP:
		return "scroll +1\n";
	case DAP_UI_SCROLL_DOWN:
		return "scroll -1\n";
	case DAP_UI_SELECT:
		return "select\n";
	case DAP_UI_MENU:
		return "menu\n";
	case DAP_UI_PLAY:
		return "play\n";
	case DAP_UI_PREV:
		return "prev\n";
	case DAP_UI_NEXT:
		return "next\n";
	default:
		return NULL;
	}
}

enum dap_ui_event dap_map_key(unsigned int code, int value)
{
	int scroll;

	if (value == 0)
		return DAP_UI_NONE;

	scroll = (value == 1 || value == 2);
	switch (code) {
	case KEY_UP:
		return scroll ? DAP_UI_SCROLL_UP : DAP_UI_NONE;
	case KEY_DOWN:
		return scroll ? DAP_UI_SCROLL_DOWN : DAP_UI_NONE;
	case KEY_ENTER:
		return value == 1 ? DAP_UI_SELECT : DAP_UI_NONE;
	case KEY_ESC:
		return value == 1 ? DAP_UI_MENU : DAP_UI_NONE;
	case KEY_SPACE:
		return value == 1 ? DAP_UI_PLAY : DAP_UI_NONE;
	case KEY_LEFT:
		return value == 1 ? DAP_UI_PREV : DAP_UI_NONE;
	case KEY_RIGHT:
		return value == 1 ? DAP_UI_NEXT : DAP_UI_NONE;
	default:
		return DAP_UI_NONE;
	}
}
