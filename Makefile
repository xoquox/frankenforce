CC = cc
SDL_CONFIG ?= sdl2-config
SDL_CFLAGS ?= $(shell $(SDL_CONFIG) --cflags)
SDL_LIBS ?= $(shell $(SDL_CONFIG) --libs)
CPPFLAGS += $(SDL_CFLAGS) -D_POSIX_C_SOURCE=200112L
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -pedantic
LDLIBS += $(SDL_LIBS) -lz -lm
SOURCES = src/main.c src/world.c src/net.c src/render.c src/menu.c
HEADERS = src/game.h src/menu.h
.PHONY: all clean test map legacy
all: frankenforce delta-craft
frankenforce: $(SOURCES) $(HEADERS) Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ $(LDFLAGS) $(LDLIBS)
delta-craft: frankenforce
	ln -sf frankenforce delta-craft
legacy:
	$(MAKE) clean
	$(MAKE) CFLAGS='-Os -std=c99 -Wall -Wextra -fomit-frame-pointer'
map:
	python3 tools/import_map.py
test: delta-craft
	./frankenforce --self-test
	python3 tests/geometry_test.py
	python3 tests/osm_test.py
	python3 tests/integration.py
	python3 tests/frontend.py
clean:
	rm -f delta-craft frankenforce
