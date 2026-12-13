#ifndef DAP_UI_H
#define DAP_UI_H

#include <stdint.h>

struct ui;

struct ui *ui_create(void);
void ui_free(struct ui *ui);

/* No newline on the line. 1 if it was an event we know. */
int ui_handle_line(struct ui *ui, const char *line);

/* 1 if the picture should be drawn again. */
int ui_tick(struct ui *ui, int ms);

void ui_draw(struct ui *ui, uint32_t *fb);
void ui_status(const struct ui *ui, char *buf, int n);

#endif
