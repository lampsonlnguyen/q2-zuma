all:
	sh build.sh
check-lang:
	python3 tools/langpack.py check
	cc -std=gnu11 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -Isrc tests/lang_check.c src/q2_lang.c -o /tmp/q2-zuma-lang-check
	/tmp/q2-zuma-lang-check lang
check: check-lang
	cc -Wall -Wextra -Werror -Isrc tests/ro_test.c src/ro.c -o /tmp/q2-zuma-ro-test
	/tmp/q2-zuma-ro-test
	cc -Wall -Wextra -Werror -Isrc tests/chain_test.c src/chain.c -lm -o /tmp/q2-zuma-chain-test
	/tmp/q2-zuma-chain-test
	cc -Wall -Wextra -Werror -Isrc tests/track_test.c src/track.c -o /tmp/q2-zuma-track-test
	/tmp/q2-zuma-track-test
	cc -Wall -Wextra -Werror -Isrc tests/scoring_test.c src/scoring.c -o /tmp/q2-zuma-scoring-test
	/tmp/q2-zuma-scoring-test
	cc -Wall -Wextra -Werror -Isrc tests/music_test.c src/music.c -o /tmp/q2-zuma-music-test
	/tmp/q2-zuma-music-test
	cc -Wall -Wextra -Werror -Isrc tests/wheel_test.c src/wheel.c -o /tmp/q2-zuma-wheel-test
	/tmp/q2-zuma-wheel-test
	cc -Wall -Wextra -Werror -Isrc tests/splash_test.c src/splash.c -o /tmp/q2-zuma-splash-test
	/tmp/q2-zuma-splash-test
	cc -Wall -Wextra -Werror -Isrc tests/resume_test.c src/resume.c -o /tmp/q2-zuma-resume-test
	/tmp/q2-zuma-resume-test
	cc -Wall -Wextra -Werror -ffunction-sections -fdata-sections -pthread -Isrc tests/mixer_test.c -Wl,--gc-sections -o /tmp/q2-zuma-mixer-test
	/tmp/q2-zuma-mixer-test
	cc -Wall -Wextra -Werror -Wno-unused-parameter -ffunction-sections -fdata-sections -pthread -Isrc tests/native_ipg_test.c src/say.c src/q2_lang.c src/zip.c src/ro.c src/gfx.c src/track.c src/chain.c src/scoring.c src/splash.c src/reconstruction.c src/dialog.c src/render_fast.c src/frog.c -Wl,--gc-sections -lm -o /tmp/q2-zuma-native-ipg-test
	/tmp/q2-zuma-native-ipg-test
	cc -Wall -Wextra -Werror -Isrc tests/reconstruction_test.c src/reconstruction.c -o /tmp/q2-zuma-reconstruction-test
	/tmp/q2-zuma-reconstruction-test
	cc -Wall -Wextra -Werror -Isrc tests/dialog_test.c src/dialog.c -o /tmp/q2-zuma-dialog-test
	/tmp/q2-zuma-dialog-test
	cc -Wall -Wextra -Werror -Isrc tests/render_fast_test.c src/render_fast.c -o /tmp/q2-zuma-render-fast-test
	/tmp/q2-zuma-render-fast-test
	PYTHONDONTWRITEBYTECODE=1 python3 tests/icon_test.py
	cc -Wall -Wextra -Werror -Isrc tests/pad_test.c src/pad.c -o /tmp/q2-zuma-pad-test
	/tmp/q2-zuma-pad-test
	PYTHONDONTWRITEBYTECODE=1 python3 tests/analyze_log_test.py
	cc -Wall -Wextra -Werror -Isrc tests/frog_test.c src/frog.c src/chain.c -lm -o /tmp/q2-zuma-frog-test
	/tmp/q2-zuma-frog-test
	cc -Wall -Wextra -Werror -Wno-unused-parameter -ffunction-sections -fdata-sections -pthread -Isrc tests/music_state_test.c src/say.c src/q2_lang.c -Wl,--gc-sections -o /tmp/q2-zuma-music-state-test
	/tmp/q2-zuma-music-state-test
	cc -Wall -Wextra -Werror -Wno-unused-parameter -ffunction-sections -fdata-sections -pthread -Isrc tests/save_state_test.c src/say.c src/q2_lang.c src/resume.c -Wl,--gc-sections -o /tmp/q2-zuma-save-state-test
	/tmp/q2-zuma-save-state-test
	cc -Wall -Wextra -Werror -pthread -Isrc tests/zip_test.c src/zip.c -o /tmp/q2-zuma-zip-test
	python3 tests/zip_fixtures.py /tmp/q2-zuma-zip-test
IPG ?= Zuma 1.0.ipg
check-ipg: check
	python3 tools/audit_ipg.py "$(IPG)"
	/tmp/q2-zuma-native-ipg-test "$(IPG)"
check-sanitize:
	cc -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -pthread -Isrc tests/zip_test.c src/zip.c -o /tmp/q2-zuma-zip-sanitize
	python3 tests/zip_fixtures.py /tmp/q2-zuma-zip-sanitize
	cc -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Isrc tests/chain_test.c src/chain.c -lm -o /tmp/q2-zuma-chain-sanitize
	/tmp/q2-zuma-chain-sanitize
	cc -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-omit-frame-pointer -Isrc tests/render_fast_test.c src/render_fast.c -o /tmp/q2-zuma-render-sanitize
	/tmp/q2-zuma-render-sanitize
clean:
	rm -rf build dist
.PHONY: all check check-lang check-ipg check-sanitize clean
