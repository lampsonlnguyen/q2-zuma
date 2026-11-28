all:
	sh build.sh
check:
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
IPG ?= Zuma 1.0.ipg
check-ipg:
	python3 tools/audit_ipg.py "$(IPG)"
clean:
	rm -rf build dist
.PHONY: all check check-ipg clean
