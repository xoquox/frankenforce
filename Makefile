CC = cc
SDL_CONFIG ?= sdl-config
SDL_CFLAGS ?= $(shell $(SDL_CONFIG) --cflags)
SDL_LIBS ?= $(shell $(SDL_CONFIG) --libs)
CPPFLAGS += $(SDL_CFLAGS) -D_POSIX_C_SOURCE=200112L
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -pedantic
LDLIBS += $(SDL_LIBS) -lz -lm
ifeq ($(OS),Windows_NT)
CPPFLAGS += -D_WIN32_WINNT=0x0500 -DWINVER=0x0500 -D__USE_MINGW_ANSI_STDIO=1
LDLIBS += -lws2_32 -lwinmm
endif
ifeq ($(FF_SDL_NET),1)
CPPFLAGS += -DFF_SDL_NET
LDLIBS += -lSDL_net
endif
ifneq ($(OS),Windows_NT)
ifeq ($(shell uname -s),Linux)
LDLIBS += -lrt
ifneq ($(shell pkg-config --exists x11 2>/dev/null && echo yes),)
CPPFLAGS += -DFF_X11 $(shell pkg-config --cflags x11)
LDLIBS += $(shell pkg-config --libs x11)
endif
ifneq ($(shell pkg-config --exists alsa 2>/dev/null && echo yes),)
CPPFLAGS += -DFF_ALSA_MIDI $(shell pkg-config --cflags alsa)
LDLIBS += $(shell pkg-config --libs alsa)
endif
endif
endif
LUA_SOURCES = $(wildcard vendor/lua/*.c)
MISSION_SOURCES = src/missions.c src/mission_scene.c $(LUA_SOURCES)
SOURCES = $(MISSION_SOURCES) src/main.c src/world.c src/net.c src/render.c src/menu.c src/licenses.c src/platform.c src/udp.c src/video.c src/visuals.c src/audio.c src/midi_output.c
HEADERS = $(wildcard vendor/lua/*.h) src/game.h src/menu.h src/licenses.h src/platform.h src/udp.h src/video.h src/types.h src/visuals.h src/audio.h src/midi_output.h
.PHONY: all clean test test-mission-routes test-mission-expansion test-mission-result test-missions test-editor test-platform test-audio test-combat test-render-cache benchmark-renderer legacy
TARGET ?= frankenforce
ifeq ($(OS),Windows_NT)
TARGET = frankenforce.exe
endif
EDITOR_TARGET = frankenforce-editor$(if $(filter Windows_NT,$(OS)),.exe,)
all: $(TARGET) $(EDITOR_TARGET)
$(EDITOR_TARGET): editor/main.c $(filter-out src/main.c,$(SOURCES)) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) editor/main.c $(filter-out src/main.c,$(SOURCES)) -Isrc -o $@ $(LDFLAGS) $(LDLIBS)
$(TARGET): $(SOURCES) $(HEADERS) Makefile
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ $(LDFLAGS) $(LDLIBS)
legacy:
	$(MAKE) clean
	$(MAKE) CFLAGS='-Os -std=c99 -Wall -Wextra -fomit-frame-pointer'
test: $(TARGET) test-mission-expansion test-mission-result test-missions test-editor test-audio test-combat test-render-cache
	SDL_AUDIODRIVER=dummy FRANKENFORCE_MIDI_DEVICE=none ./$(TARGET) --self-test
	python3 tests/geometry_test.py
	python3 tests/village_test.py
	python3 tests/gardens_test.py
	python3 tests/bridge_test.py
	python3 tests/transit_test.py
	python3 tests/gait_test.py
	python3 tests/parking_test.py
	python3 tests/survey_test.py
	python3 tests/osm_test.py
	python3 tests/integration.py
	python3 tests/arsenal_network.py
	python3 tests/swimming_network.py
	python3 tests/ferry_network.py
	python3 tests/frontend.py
	python3 tests/audio_integration.py
	$(MAKE) test-platform
benchmark-renderer:
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/cache_benchmark.c src/world.c $(MISSION_SOURCES) src/render.c src/visuals.c src/platform.c src/video.c -Isrc -o build/renderer-benchmark $(LDFLAGS) $(LDLIBS)
test-render-cache:
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/render_cache_test.c src/world.c $(MISSION_SOURCES) src/render.c src/visuals.c src/platform.c src/video.c -Isrc -o /tmp/frankenforce-cache-test $(LDFLAGS) $(LDLIBS)
	/tmp/frankenforce-cache-test
test-combat:
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/combat_test.c src/world.c $(MISSION_SOURCES) src/platform.c src/video.c -Isrc -o /tmp/frankenforce-combat-test $(LDFLAGS) $(LDLIBS)
	/tmp/frankenforce-combat-test
test-audio:
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/audio_test.c src/audio.c src/platform.c src/video.c -Isrc -o /tmp/frankenforce-audio-test $(LDFLAGS) $(LDLIBS)
	SDL_AUDIODRIVER=dummy /tmp/frankenforce-audio-test
test-platform:
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/platform_test.c src/platform.c src/video.c -Isrc -o /tmp/frankenforce-platform-test $(LDFLAGS) $(LDLIBS)
	SDL_VIDEODRIVER=dummy /tmp/frankenforce-platform-test
clean:
	rm -f frankenforce frankenforce.exe frankenforce-editor frankenforce-editor.exe

test-missions:
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/missions_test.c src/world.c $(MISSION_SOURCES) src/platform.c src/video.c -Isrc -o /tmp/frankenforce-missions-test $(LDFLAGS) $(LDLIBS)
	/tmp/frankenforce-missions-test
test-editor: frankenforce-editor
	./frankenforce-editor --self-test

build/mission-result-test: tests/mission_result_test.c $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/mission_result_test.c $(filter-out src/main.c,$(SOURCES)) -Isrc -o build/mission-result-test $(LDFLAGS) $(LDLIBS)
test-mission-result: build/mission-result-test
	python3 tests/mission_result.py

build/mission-expansion-test: tests/mission_expansion_test.c $(MISSION_SOURCES) src/world.c $(HEADERS)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/mission_expansion_test.c src/world.c $(MISSION_SOURCES) src/platform.c src/video.c -Isrc -o $@ $(LDFLAGS) $(LDLIBS)
test-mission-expansion: build/mission-expansion-test
	python3 tests/mission_expansion.py

build/mission-routes-test: tests/mission_routes_test.c $(MISSION_SOURCES) src/world.c $(HEADERS)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/mission_routes_test.c src/world.c $(MISSION_SOURCES) src/platform.c src/video.c -Isrc -o $@ $(LDFLAGS) $(LDLIBS)
test-mission-routes: build/mission-routes-test
	./build/mission-routes-test

build/mission-scene-capture: tests/mission_scene_capture.c $(MISSION_SOURCES) src/world.c src/render.c $(HEADERS)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/mission_scene_capture.c src/world.c $(MISSION_SOURCES) src/render.c src/visuals.c src/platform.c src/video.c -Isrc -o $@ $(LDFLAGS) $(LDLIBS)
