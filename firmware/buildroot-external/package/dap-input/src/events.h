#ifndef DAP_EVENTS_H
#define DAP_EVENTS_H

/*
 * Click-wheel events. The USB keyboard backend and the later
 * Input-board driver both emit these names, one per line:
 *   scroll +1
 *   scroll -1
 *   select
 *   menu
 *   play
 *   prev
 *   next
 * The Input-board (ATtiny1616 on i2c1) does not exist yet. Its
 * address and IRQ trigger are TBD.
 */

enum dap_ui_event {
	DAP_UI_NONE = 0,
	DAP_UI_SCROLL_UP,
	DAP_UI_SCROLL_DOWN,
	DAP_UI_SELECT,
	DAP_UI_MENU,
	DAP_UI_PLAY,
	DAP_UI_PREV,
	DAP_UI_NEXT,
};

const char *dap_ui_event_line(enum dap_ui_event ev);

/* value is the evdev key value: 0 release, 1 press, 2 repeat. */
enum dap_ui_event dap_map_key(unsigned int code, int value);

#endif
