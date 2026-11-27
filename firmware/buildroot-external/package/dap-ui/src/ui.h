#ifndef DAP_UI_H
#define DAP_UI_H

#include <stdint.h>

struct ui;

struct ui *ui_create(void);
void ui_free(struct ui *ui);

/* One line, no newline. Returns 1 if it was a known event. */
int ui_handle_line(struct ui *ui, const char *line);

/* Returns 1 when the picture should be redrawn. */
int ui_tick(struct ui *ui, int ms);

void ui_draw(struct ui *ui, uint32_t *fb);
void ui_status(const struct ui *ui, char *buf, int n);

#endif
