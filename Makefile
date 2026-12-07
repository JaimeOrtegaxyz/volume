PREFIX ?= $(HOME)/.local
BIN := volume

$(BIN): volume.c
	clang -O2 -Wall -mmacosx-version-min=13.0 $< -o $@ -framework CoreAudio -framework AudioToolbox

install: $(BIN)
	install -d $(PREFIX)/bin
	install -m 755 $(BIN) $(PREFIX)/bin/$(BIN)

clean:
	rm -f $(BIN)

.PHONY: install clean
