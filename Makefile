CC ?= gcc
CFLAGS ?= -Wall -Wextra
PREFIX ?= /usr/local

nct: nct.c
	$(CC) $(CFLAGS) -o nct nct.c

install: nct
	mkdir -p $(DESTDIR)$(PREFIX)/bin
	install -m755 nct $(DESTDIR)$(PREFIX)/bin/nct

test: nct
	./test.sh

clean:
	rm -f nct

.PHONY: install test clean
