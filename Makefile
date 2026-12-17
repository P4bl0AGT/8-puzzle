CC = gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2

ifeq ($(OS),Windows_NT)
EXEEXT = .exe
endif

.PHONY: all clean

all: main$(EXEEXT)

main$(EXEEXT): main.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LDFLAGS) $(LDLIBS) -o $@

main-debug$(EXEEXT): main.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -O0 -g $< $(LDFLAGS) $(LDLIBS) -o $@

clean:
ifeq ($(OS),Windows_NT)
	powershell -NoProfile -Command "Remove-Item -LiteralPath 'main.exe','main-debug.exe' -ErrorAction SilentlyContinue"
else
	$(RM) main main-debug
endif
