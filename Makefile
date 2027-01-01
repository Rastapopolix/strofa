all: build/strofa.wasm web/index.html
build/strofa.wasm: $(wildcard src/*)
	mkdir -p build && clang --target=wasm32 -O2 -std=c11 -Wall -Wextra -Wdouble-promotion -fno-builtin -nostdlib -ffreestanding -Wl,--no-entry -Wl,-z,stack-size=32768 -o $@ src/strofa.c
web/index.html: build/strofa.wasm web/page.html web/fm1.src.html web/shell.js web/record.js web/midifile.js web/words.js web/travel.js web/mk.py web/tm.woff
	python3 web/mk.py
test: build/strofa.wasm
	node tests/test.mjs
	node tests/track.mjs
	node tests/answer.mjs
	node tests/songs.mjs
	node tests/midi.mjs
	node tests/midifile.mjs
	node tests/gear.mjs
	node tests/gear_cc.mjs
	node tests/move.mjs
	node tests/note.mjs
	node tests/lush.mjs
	node tests/tied.mjs
	node tests/prog.mjs
	node tests/scales.mjs
	node tests/knobs.mjs
	node tests/halves.mjs
	node tests/perc.mjs
	node tests/bars.mjs
	node tests/kits.mjs
	node tests/chip.mjs
	node tests/octave.mjs
	node tests/riff.mjs
	node tests/key.mjs
	node tests/drums.mjs
	node tests/spot.mjs
	node tests/perform.mjs
	node tests/build.mjs
	node tests/listen.mjs
	node tests/feel.mjs
	node tests/grid.mjs
	node tests/place.mjs
	node tests/click.mjs
	node tests/rhyme.mjs
	node tests/words.mjs
	node tests/travel.mjs
	node tests/panel.mjs
	node tests/keys.mjs
	node tests/boot.mjs
	node tests/ui.mjs
