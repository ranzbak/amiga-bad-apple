# the song as a module: docs/music.md
music:
	tools/music/run.sh
	tools/music/listen.sh
test-player:
	@mkdir -p build
	gcc -O1 -g -Wall -fsanitize=address,undefined -o build/test-player tests/player.c src/player.c && build/test-player
.PHONY: music test-player
