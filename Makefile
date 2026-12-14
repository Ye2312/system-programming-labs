.PHONY: all test check clean demo bench evidence metrics extras sanitize valgrind

all test clean:
	$(MAKE) -C asm $@
	$(MAKE) -C make $@

check bench evidence extras sanitize valgrind:
	$(MAKE) -C asm $@

metrics:
	$(MAKE) -C asm/part1 metrics

demo:
	$(MAKE) -C make demo
