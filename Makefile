all:
	sh build.sh
check:
	cc -Wall -Wextra -Werror -Isrc tests/ro_test.c src/ro.c -o /tmp/q2-zuma-ro-test
	/tmp/q2-zuma-ro-test
	cc -Wall -Wextra -Werror -Isrc tests/chain_test.c src/chain.c -lm -o /tmp/q2-zuma-chain-test
	/tmp/q2-zuma-chain-test
	cc -Wall -Wextra -Werror -Isrc tests/track_test.c src/track.c -o /tmp/q2-zuma-track-test
	/tmp/q2-zuma-track-test
clean:
	rm -rf build dist
.PHONY: all check clean
