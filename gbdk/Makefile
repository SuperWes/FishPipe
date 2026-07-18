PROJECT_NAME := fish-pipe
ROM := build/$(PROJECT_NAME).gb
DMG_TEST_ROM := build/$(PROJECT_NAME)-dmg-test.gb

GBDK_HOME ?=
LCC := $(GBDK_HOME)/bin/lcc
PNG2ASSET := $(GBDK_HOME)/bin/png2asset
HOST_CC ?= cc

GAME_SOURCES := \
	src/main.c \
	src/board.c \
	src/rules.c \
	src/campaign.c \
	src/story_content.c \
	src/scores.c \
	generated/title.c \
	generated/story_map.c \
	generated/playfield.c \
	generated/pipes_bg.c \
	generated/pipes_sprite.c \
	generated/junk_bg.c \
	generated/junk_sprite.c \
	generated/fish.c \
	generated/bubble.c \
	generated/title_seaweed.c

GENERATED_HEADERS := \
	generated/title.h \
	generated/story_map.h \
	generated/playfield.h \
	generated/pipes_bg.h \
	generated/pipes_sprite.h \
	generated/junk_bg.h \
	generated/junk_sprite.h \
	generated/fish.h \
	generated/bubble.h \
	generated/title_seaweed.h

LCCFLAGS := \
	-Wm-yn"FISH PIPE" \
	-Wm-yc \
	-Wl-yt0x1B \
	-Wm-ya1 \
	-Wm-yoA \
	-autobank \
	-Wb-ext=.rel \
	-Wl-j \
	-Isrc \
	-Igenerated

.PHONY: all rom rom-dmg-test assets test check-gbdk clean

all: rom

rom: check-gbdk assets $(ROM)

rom-dmg-test: check-gbdk assets $(DMG_TEST_ROM)

check-gbdk:
	@test -x "$(LCC)" || (echo "Set GBDK_HOME to a GBDK-2020 installation." && exit 1)
	@test -x "$(PNG2ASSET)" || (echo "png2asset was not found under GBDK_HOME." && exit 1)

assets: $(GAME_SOURCES) $(GENERATED_HEADERS)

build:
	mkdir -p build

generated:
	mkdir -p generated

generated/title.c: ../assets/backgrounds/title.png | generated
	$(PNG2ASSET) $< -c $@ -map -noflip -b 255

generated/title.h: generated/title.c

generated/story_map.c: ../assets/backgrounds/story_map.png | generated
	$(PNG2ASSET) $< -c $@ -map -noflip -b 255

generated/story_map.h: generated/story_map.c

generated/playfield.c: ../assets/backgrounds/bg1.png | generated
	$(PNG2ASSET) $< -c $@ -map -noflip -b 255

generated/playfield.h: generated/playfield.c

generated/pipes_bg.c: ../assets/sprites/pipes.png | generated
	$(PNG2ASSET) $< -c $@ -map -noflip -b 255

generated/pipes_bg.h: generated/pipes_bg.c

generated/pipes_sprite.c: ../assets/sprites/pipes.png | generated
	$(PNG2ASSET) $< -c $@ -sw 16 -sh 16 -spr8x16 -px 8 -py 8 -b 255

generated/pipes_sprite.h: generated/pipes_sprite.c

generated/junk_bg.c: ../assets/sprites/junk.png | generated
	$(PNG2ASSET) $< -c $@ -map -noflip -b 255

generated/junk_bg.h: generated/junk_bg.c

generated/junk_sprite.c: ../assets/sprites/junk.png | generated
	$(PNG2ASSET) $< -c $@ -sw 16 -sh 16 -spr8x16 -px 8 -py 8 -b 255

generated/junk_sprite.h: generated/junk_sprite.c

generated/fish.c: ../assets/sprites/fish.png | generated
	$(PNG2ASSET) $< -c $@ -sw 16 -sh 16 -spr8x16 -px 8 -py 8 -b 255

generated/fish.h: generated/fish.c

generated/bubble.c: ../assets/sprites/bubble.png | generated
	$(PNG2ASSET) $< -c $@ -sw 16 -sh 16 -spr8x16 -px 8 -py 8 -b 255

generated/bubble.h: generated/bubble.c

generated/title_seaweed.c: ../assets/sprites/seaweed.png | generated
	$(PNG2ASSET) $< -c $@ -sw 16 -sh 16 -spr8x16 -px 8 -py 8 -b 255

generated/title_seaweed.h: generated/title_seaweed.c

$(ROM): $(GAME_SOURCES) $(GENERATED_HEADERS) | build
	$(LCC) $(LCCFLAGS) -o $@ $(GAME_SOURCES)

$(DMG_TEST_ROM): $(GAME_SOURCES) $(GENERATED_HEADERS) | build
	$(LCC) $(filter-out -Wm-yc,$(LCCFLAGS)) -o $@ $(GAME_SOURCES)

build/test-board: tests/test_board.c src/board.c src/board.h | build
	$(HOST_CC) -std=c99 -Wall -Wextra -Werror -Isrc tests/test_board.c src/board.c -o $@

build/test-rules: tests/test_rules.c src/rules.c src/rules.h | build
	$(HOST_CC) -std=c99 -Wall -Wextra -Werror -Isrc tests/test_rules.c src/rules.c -o $@

build/test-scores: tests/test_scores.c src/scores.c src/scores.h | build
	$(HOST_CC) -std=c99 -Wall -Wextra -Werror -Isrc tests/test_scores.c src/scores.c -o $@

build/test-campaign: tests/test_campaign.c src/campaign.c src/campaign.h | build
	$(HOST_CC) -std=c99 -Wall -Wextra -Werror -Isrc tests/test_campaign.c src/campaign.c -o $@

test: build/test-board build/test-rules build/test-scores build/test-campaign
	./build/test-board
	./build/test-rules
	./build/test-scores
	./build/test-campaign

clean:
	rm -f build/$(PROJECT_NAME).gb build/$(PROJECT_NAME).map
	rm -f build/$(PROJECT_NAME)-dmg-test.gb build/$(PROJECT_NAME)-dmg-test.map
	rm -f build/$(PROJECT_NAME)-dmg-test.noi
	rm -f build/$(PROJECT_NAME).noi build/test-board build/test-rules
	rm -f build/test-scores build/test-campaign
	rm -f *.o *.lst *.map *.ihx *.sym *.cdb *.adb *.asm *.noi *.rst *.rel
