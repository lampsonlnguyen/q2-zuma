all:
	sh build.sh
check:
	cc -Wall -Wextra -Werror -Isrc tests/ro_test.c src/ro.c -o /tmp/q2-zuma-ro-test
	/tmp/q2-zuma-ro-test
clean:
	rm -rf build dist
.PHONY: all check clean
