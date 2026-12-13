# 640x480 player. `make host` writes PNGs. The target build presents
# through DRM/KMS (libdrm) and does not link the PNG writer.

CC ?= gcc
CFLAGS ?= -Wall -Wextra -Isrc
COMMON = src/main.c src/ui.c src/draw.c src/art.c

.PHONY: all host clean

all: dap-ui

dap-ui: $(COMMON) src/drm_present.c
	$(CC) $(CFLAGS) $(DRM_INCLUDE) -DDAP_UI_DRM -o $@ $(COMMON) src/drm_present.c $(LDFLAGS) -ldrm

host:
	$(CC) -Wall -Wextra -Isrc -DDAP_UI_PNG -o dap-ui $(COMMON) src/png_write.c -lz

clean:
	rm -f dap-ui
