#include "ui.h"
#include "draw.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/*
 * Demo library. Shown when /media/music is not a mount. Titles are
 * placeholders. A mounted exFAT card replaces this table; removing
 * the card puts it back. dap-play is not started from here.
 */
struct node {
	const char *list_name;
	const char *title;
	const char *artist;
	const char *album;
	int duration_ms;
	int is_dir;
	int parent;
	int child0;
	int nchild;
};

static const int demo_kids[] = {
	1, 2,
	3, 4, 5,
	6, 7,
};

static const struct node demo_nodes[] = {
	{ "Music", NULL, NULL, NULL, 0, 1, -1, 0, 2 },
	{ "North Room", NULL, NULL, NULL, 0, 1, 0, 2, 3 },
	{ "South Room", NULL, NULL, NULL, 0, 1, 0, 5, 2 },
	{ "01 First Light.flac", "First Light", "Demo Artist", "North Room",
	  220000, 0, 1, 0, 0 },
	{ "02 Window.flac", "Window", "Demo Artist", "North Room",
	  245000, 0, 1, 0, 0 },
	{ "03 Last Call.flac", "Last Call", "Demo Artist", "North Room",
	  178000, 0, 1, 0, 0 },
	{ "01 Platform.flac", "Platform", "Demo Artist", "South Room",
	  192000, 0, 2, 0, 0 },
	{ "02 Tunnel.wav", "Tunnel", "Demo Artist", "South Room",
	  301000, 0, 2, 0, 0 },
};

#define LIST_ROWS 10
#define MUSIC_ROOT "/media/music"
#define MUSIC_MAX 160
#define MUSIC_PER_DIR 48
#define MUSIC_DEPTH 6
#define NAME_CAP 55

static const struct node *nodes = demo_nodes;
static const int *child_ix = demo_kids;

static char card_list[MUSIC_MAX][NAME_CAP + 1];
static char card_title[MUSIC_MAX][NAME_CAP + 1];
static struct node card_nodes[MUSIC_MAX];
static int card_kids[MUSIC_MAX];
static int card_n;
static int card_on;
static dev_t card_dev;

struct dirent_item {
	char name[256];
	int is_dir;
};

static int is_audio(const char *name)
{
	static const char *exts[] = {
		"flac", "mp3", "wav", "ogg", "aac", "m4a", NULL
	};
	const char *dot = strrchr(name, '.');
	int i;

	if (!dot || dot == name || !dot[1])
		return 0;
	dot++;
	for (i = 0; exts[i]; i++) {
		const char *a = dot;
		const char *b = exts[i];

		while (*a && *b &&
		       tolower((unsigned char)*a) == (unsigned char)*b) {
			a++;
			b++;
		}
		if (*a == '\0' && *b == '\0')
			return 1;
	}
	return 0;
}

static int item_cmp(const void *a, const void *b)
{
	const struct dirent_item *ea = a;
	const struct dirent_item *eb = b;

	if (ea->is_dir != eb->is_dir)
		return eb->is_dir - ea->is_dir;
	return strcmp(ea->name, eb->name);
}

static int add_card(const char *list, const char *title, int is_dir, int parent)
{
	struct node *n;

	if (card_n >= MUSIC_MAX)
		return -1;
	snprintf(card_list[card_n], sizeof card_list[card_n], "%s", list);
	n = &card_nodes[card_n];
	memset(n, 0, sizeof *n);
	n->list_name = card_list[card_n];
	if (title) {
		snprintf(card_title[card_n], sizeof card_title[card_n], "%s", title);
		n->title = card_title[card_n];
	}
	n->is_dir = is_dir;
	n->parent = parent;
	return card_n++;
}

static void link_card(void)
{
	int counts[MUSIC_MAX];
	int fill[MUSIC_MAX];
	int i;
	int cursor = 0;

	memset(counts, 0, sizeof counts);
	for (i = 0; i < card_n; i++) {
		int p = card_nodes[i].parent;

		if (p >= 0 && p < card_n)
			counts[p]++;
	}
	for (i = 0; i < card_n; i++) {
		card_nodes[i].child0 = cursor;
		cursor += counts[i];
		fill[i] = 0;
	}
	for (i = 0; i < card_n; i++) {
		int p = card_nodes[i].parent;
		int slot;

		if (p < 0)
			continue;
		slot = card_nodes[p].child0 + fill[p]++;
		if (slot >= 0 && slot < MUSIC_MAX)
			card_kids[slot] = i;
	}
	for (i = 0; i < card_n; i++)
		card_nodes[i].nchild = counts[i];
}

static void title_from(const char *name, char *dst, int n)
{
	const char *dot = strrchr(name, '.');
	int len;

	if (!dot || dot == name)
		dot = name + strlen(name);
	len = (int)(dot - name);
	if (len >= n)
		len = n - 1;
	memcpy(dst, name, (size_t)len);
	dst[len] = '\0';
}

static void walk_music(const char *path, int parent, int depth)
{
	DIR *d;
	struct dirent *de;
	struct dirent_item items[MUSIC_PER_DIR];
	int n = 0;
	int i;

	if (depth >= MUSIC_DEPTH)
		return;
	d = opendir(path);
	if (!d)
		return;
	while ((de = readdir(d)) != NULL) {
		char full[320];
		struct stat st;
		int dir;

		if (de->d_name[0] == '.')
			continue;
		if (strlen(path) + 1 + strlen(de->d_name) >= sizeof full)
			continue;
		snprintf(full, sizeof full, "%s/%s", path, de->d_name);
		if (lstat(full, &st) != 0)
			continue;
		if (S_ISLNK(st.st_mode))
			continue;
		dir = S_ISDIR(st.st_mode);
		if (!dir && !is_audio(de->d_name))
			continue;
		if (n >= MUSIC_PER_DIR)
			continue;
		snprintf(items[n].name, sizeof items[n].name, "%s", de->d_name);
		items[n].is_dir = dir;
		n++;
	}
	closedir(d);
	qsort(items, (size_t)n, sizeof items[0], item_cmp);
	for (i = 0; i < n; i++) {
		char full[320];
		char title[NAME_CAP + 1];
		int id;

		snprintf(full, sizeof full, "%s/%s", path, items[i].name);
		if (items[i].is_dir) {
			id = add_card(items[i].name, NULL, 1, parent);
			if (id < 0)
				return;
			walk_music(full, id, depth + 1);
		} else {
			title_from(items[i].name, title, (int)sizeof title);
			if (add_card(items[i].name, title, 0, parent) < 0)
				return;
		}
	}
}

static int music_mounted(dev_t *dev)
{
	struct stat here, parent;

	if (stat(MUSIC_ROOT, &here) != 0 || !S_ISDIR(here.st_mode))
		return 0;
	if (stat("/media", &parent) != 0)
		return 0;
	if (here.st_dev == parent.st_dev)
		return 0;
	*dev = here.st_dev;
	return 1;
}

static int scan_card(void)
{
	card_n = 0;
	if (add_card("music", NULL, 1, -1) < 0)
		return -1;
	walk_music(MUSIC_ROOT, 0, 0);
	link_card();
	return 0;
}

static void use_demo(void)
{
	nodes = demo_nodes;
	child_ix = demo_kids;
	card_on = 0;
}

struct ui {
	int folder;
	int cursor;
	int window;
	int screen_wps;
	int track;
	int paused;
	int elapsed_ms;
	int volume;
	int volume_left;
	char path[128];
	char rows[LIST_ROWS][64];
	const char *row_ptr[LIST_ROWS];
};

static void reset_nav(struct ui *ui)
{
	ui->folder = 0;
	ui->cursor = 0;
	ui->window = 0;
	ui->screen_wps = 0;
	ui->track = -1;
	ui->elapsed_ms = 0;
	ui->paused = 0;
	ui->volume_left = 0;
}

/* 1 when the picture source changed. Missing card keeps the demo. */
static int library_sync(struct ui *ui)
{
	dev_t dev;

	if (!music_mounted(&dev)) {
		if (!card_on)
			return 0;
		use_demo();
		reset_nav(ui);
		return 1;
	}
	if (card_on && dev == card_dev)
		return 0;
	if (scan_card() != 0) {
		use_demo();
		reset_nav(ui);
		return 1;
	}
	card_dev = dev;
	nodes = card_nodes;
	child_ix = card_kids;
	card_on = 1;
	reset_nav(ui);
	return 1;
}

struct ui *ui_create(void)
{
	struct ui *ui = calloc(1, sizeof *ui);

	if (!ui)
		return NULL;
	ui->folder = 0;
	ui->volume = 12;
	ui->track = -1;
	use_demo();
	library_sync(ui);
	return ui;
}

void ui_free(struct ui *ui)
{
	free(ui);
}

static int highlighted(const struct ui *ui)
{
	const struct node *dir = &nodes[ui->folder];

	if (ui->cursor < 0 || ui->cursor >= dir->nchild)
		return -1;
	return child_ix[dir->child0 + ui->cursor];
}

static void clamp_window(struct ui *ui)
{
	const struct node *dir = &nodes[ui->folder];

	if (dir->nchild <= 0) {
		ui->cursor = 0;
		ui->window = 0;
		return;
	}
	if (ui->cursor < 0)
		ui->cursor = 0;
	if (ui->cursor >= dir->nchild)
		ui->cursor = dir->nchild - 1;
	if (ui->cursor < ui->window)
		ui->window = ui->cursor;
	if (ui->cursor >= ui->window + LIST_ROWS)
		ui->window = ui->cursor - LIST_ROWS + 1;
}

static void move_cursor(struct ui *ui, int delta)
{
	ui->cursor += delta;
	clamp_window(ui);
}

static void enter_dir(struct ui *ui, int node)
{
	ui->folder = node;
	ui->cursor = 0;
	ui->window = 0;
	ui->screen_wps = 0;
	ui->volume_left = 0;
}

static void start_track(struct ui *ui, int node)
{
	ui->track = node;
	ui->paused = 0;
	ui->elapsed_ms = 0;
	ui->screen_wps = 1;
	ui->volume_left = 0;
	ui->folder = nodes[node].parent;
}

static void step_track(struct ui *ui, int delta)
{
	int parent, pos, i, np, n;
	const struct node *dir;

	if (ui->track < 0) {
		if (!ui->screen_wps)
			move_cursor(ui, delta > 0 ? LIST_ROWS : -LIST_ROWS);
		return;
	}
	parent = nodes[ui->track].parent;
	dir = &nodes[parent];
	pos = -1;
	for (i = 0; i < dir->nchild; i++) {
		if (child_ix[dir->child0 + i] == ui->track)
			pos = i;
	}
	if (pos < 0)
		return;
	np = pos + delta;
	if (np < 0)
		np = 0;
	if (np >= dir->nchild)
		np = dir->nchild - 1;
	n = child_ix[dir->child0 + np];
	if (nodes[n].is_dir)
		return;
	ui->track = n;
	ui->elapsed_ms = 0;
	ui->paused = 0;
	ui->screen_wps = 1;
	ui->volume_left = 0;
	ui->folder = parent;
}

static void go_parent(struct ui *ui)
{
	int parent, i;
	const struct node *dir;

	if (ui->screen_wps) {
		ui->screen_wps = 0;
		ui->volume_left = 0;
		if (ui->track >= 0)
			ui->folder = nodes[ui->track].parent;
		return;
	}
	parent = nodes[ui->folder].parent;
	if (parent < 0)
		return;
	dir = &nodes[parent];
	ui->cursor = 0;
	for (i = 0; i < dir->nchild; i++) {
		if (child_ix[dir->child0 + i] == ui->folder)
			ui->cursor = i;
	}
	ui->folder = parent;
	ui->window = 0;
	clamp_window(ui);
}

static void on_select(struct ui *ui)
{
	int n;

	if (ui->screen_wps) {
		ui->screen_wps = 0;
		ui->volume_left = 0;
		return;
	}
	n = highlighted(ui);
	if (n < 0)
		return;
	if (nodes[n].is_dir)
		enter_dir(ui, n);
	else
		start_track(ui, n);
}

static void on_play(struct ui *ui)
{
	int n;

	ui->volume_left = 0;
	if (ui->screen_wps && ui->track >= 0) {
		ui->paused = !ui->paused;
		return;
	}
	n = highlighted(ui);
	if (n >= 0 && !nodes[n].is_dir)
		start_track(ui, n);
	else if (ui->track >= 0) {
		ui->screen_wps = 1;
		ui->paused = !ui->paused;
	}
}

static void on_scroll(struct ui *ui, int dir)
{
	if (ui->screen_wps) {
		ui->volume += dir;
		if (ui->volume < 0)
			ui->volume = 0;
		if (ui->volume > DAP_VOL_MAX)
			ui->volume = DAP_VOL_MAX;
		ui->volume_left = 2000;
		return;
	}
	move_cursor(ui, -dir);
}

int ui_handle_line(struct ui *ui, const char *line)
{
	char buf[64];
	size_t n;

	if (!line)
		return 0;
	n = strlen(line);
	while (n && (line[n - 1] == '\n' || line[n - 1] == '\r' ||
		     line[n - 1] == ' '))
		n--;
	if (n >= sizeof buf)
		n = sizeof buf - 1;
	memcpy(buf, line, n);
	buf[n] = '\0';

	if (!strcmp(buf, "scroll +1"))
		on_scroll(ui, +1);
	else if (!strcmp(buf, "scroll -1"))
		on_scroll(ui, -1);
	else if (!strcmp(buf, "select"))
		on_select(ui);
	else if (!strcmp(buf, "menu"))
		go_parent(ui);
	else if (!strcmp(buf, "play"))
		on_play(ui);
	else if (!strcmp(buf, "prev"))
		step_track(ui, -1);
	else if (!strcmp(buf, "next"))
		step_track(ui, +1);
	else
		return 0;
	return 1;
}

int ui_tick(struct ui *ui, int ms)
{
	int changed = 0;
	int sec_before;

	if (ms < 0)
		ms = 0;
	if (library_sync(ui))
		changed = 1;
	if (ui->volume_left > 0) {
		ui->volume_left -= ms;
		if (ui->volume_left <= 0) {
			ui->volume_left = 0;
			changed = 1;
		}
	}
	if (ui->screen_wps && ui->track >= 0 && !ui->paused) {
		sec_before = ui->elapsed_ms / 1000;
		ui->elapsed_ms += ms;
		if (ui->elapsed_ms > nodes[ui->track].duration_ms)
			ui->elapsed_ms = nodes[ui->track].duration_ms;
		if (ui->elapsed_ms / 1000 != sec_before)
			changed = 1;
	}
	return changed;
}

static void build_path(struct ui *ui)
{
	int chain[8];
	int n = 0;
	int folder = ui->folder;
	int i;
	size_t used = 0;

	while (folder >= 0 && n < 8) {
		chain[n++] = folder;
		folder = nodes[folder].parent;
	}
	ui->path[0] = '\0';
	for (i = n - 1; i >= 0; i--) {
		const char *name = nodes[chain[i]].list_name;
		size_t len = strlen(name);

		if (used && used + 3 < sizeof ui->path) {
			memcpy(ui->path + used, " / ", 3);
			used += 3;
		}
		if (used + len >= sizeof ui->path)
			break;
		memcpy(ui->path + used, name, len);
		used += len;
		ui->path[used] = '\0';
	}
}

void ui_draw(struct ui *ui, uint32_t *fb)
{
	if (ui->screen_wps && ui->track >= 0) {
		struct dap_wps_view wps;
		const struct node *t = &nodes[ui->track];
		const struct node *dir = &nodes[t->parent];
		int i, index = 1;

		for (i = 0; i < dir->nchild; i++) {
			if (child_ix[dir->child0 + i] == ui->track)
				index = i + 1;
		}
		memset(&wps, 0, sizeof wps);
		wps.title = t->title;
		wps.artist = t->artist;
		wps.album = t->album;
		wps.transport = ui->paused ? "pause" : "play";
		wps.elapsed_ms = ui->elapsed_ms;
		wps.duration_ms = t->duration_ms;
		wps.index = index;
		wps.count = dir->nchild;
		wps.show_volume = ui->volume_left > 0;
		wps.volume = ui->volume;
		dap_draw_wps(fb, &wps);
		return;
	}

	{
		struct dap_list_view list;
		const struct node *dir = &nodes[ui->folder];
		int i, n = 0;

		build_path(ui);
		for (i = ui->window; i < dir->nchild && n < LIST_ROWS; i++) {
			int child = child_ix[dir->child0 + i];
			const struct node *c = &nodes[child];

			snprintf(ui->rows[n], sizeof ui->rows[n], "%s%s",
				 c->list_name, c->is_dir ? "/" : "");
			ui->row_ptr[n] = ui->rows[n];
			n++;
		}
		memset(&list, 0, sizeof list);
		list.path = ui->path;
		list.rows = ui->row_ptr;
		list.nrows = n;
		list.selected = ui->cursor - ui->window;
		dap_draw_list(fb, &list);
	}
}

void ui_status(const struct ui *ui, char *buf, int n)
{
	const char *row = "";
	int h = highlighted(ui);

	if (!ui->screen_wps && h >= 0)
		row = nodes[h].list_name;
	snprintf(buf, n,
		 "screen=%s path=%s row=%s track=%s paused=%d vol=%d showvol=%d elapsed=%d",
		 ui->screen_wps ? "wps" : "list",
		 nodes[ui->folder].list_name,
		 row,
		 ui->track >= 0 ? nodes[ui->track].title : "-",
		 ui->paused, ui->volume, ui->volume_left > 0, ui->elapsed_ms);
}
