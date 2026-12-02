CC = cc
SDL_CONFIG ?= sdl-config
SDL_CFLAGS ?= $(shell $(SDL_CONFIG) --cflags)
SDL_LIBS ?= $(shell $(SDL_CONFIG) --libs)
CPPFLAGS += $(SDL_CFLAGS) -D_POSIX_C_SOURCE=200112L
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -pedantic
LDLIBS += $(SDL_LIBS) -lz -lm
ifeq ($(OS),Windows_NT)
CPPFLAGS += -D_WIN32_WINNT=0x0500 -DWINVER=0x0500 -D__USE_MINGW_ANSI_STDIO=1
LDLIBS += -lws2_32
endif
ifeq ($(FF_SDL_NET),1)
CPPFLAGS += -DFF_SDL_NET
LDLIBS += -lSDL_net
endif
ifneq ($(OS),Windows_NT)
ifeq ($(shell uname -s),Linux)
LDLIBS += -lrt
endif
endif
SOURCES = src/main.c src/world.c src/net.c src/render.c src/menu.c src/platform.c src/udp.c src/video.c src/visuals.c
HEADERS = src/game.h src/menu.h src/platform.h src/udp.h src/video.h src/types.h src/visuals.h
.PHONY: all clean test test-platform legacy
TARGET ?= frankenforce
ifeq ($(OS),Windows_NT)
TARGET = frankenforce.exe
endif
all: $(TARGET)
$(TARGET): $(SOURCES) $(HEADERS) Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ $(LDFLAGS) $(LDLIBS)
legacy:
	$(MAKE) clean
	$(MAKE) CFLAGS='-Os -std=c99 -Wall -Wextra -fomit-frame-pointer'
test: $(TARGET)
	./$(TARGET) --self-test
	python3 tests/geometry_test.py
	python3 tests/village_test.py
	python3 tests/gardens_test.py
	python3 tests/parking_test.py
	python3 tests/survey_test.py
	python3 tests/osm_test.py
	python3 tests/integration.py
	python3 tests/frontend.py
	$(MAKE) test-platform
test-platform:
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/platform_test.c src/platform.c src/video.c -Isrc -o /tmp/frankenforce-platform-test $(LDFLAGS) $(LDLIBS)
	SDL_VIDEODRIVER=dummy /tmp/frankenforce-platform-test
clean:
	rm -f frankenforce frankenforce.exe
