# Odyink GUI build

.DEFAULT_GOAL := all
.PHONY: all gui cui clean help

all: gui

gui:
	cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
	cmake --build build --target OdyinkServerGUI OdyinkClientGUI -j
	@echo "GUI executables:"
	@echo "  build/server/OdyinkServerGUI"
	@echo "  build/client/OdyinkClientGUI"
	@echo "Run server and client from separate working directories."

cui:
	$(MAKE) -C tui/server cui
	$(MAKE) -C tui/client cui
	@echo "CUI executables:"
	@echo "  build/server/OdyinkServer"
	@echo "  build/client/OdyinkClient"
	@echo "Run server and client from separate working directories."

clean:
	rm -rf build
	$(MAKE) -C tui/server clean
	$(MAKE) -C tui/client clean

help:
	@echo "Usage: make [target]"
	@echo ""
	@echo "Targets:"
	@echo "  all        same as gui (default)"
	@echo "  gui        build both GUI applications"
	@echo "  cui        build both legacy CUI applications"
	@echo "  clean      remove build/ and clean both applications"
	@echo "  help       show this help"
	@echo ""
	@echo "GUI executables: build/server/OdyinkServerGUI and build/client/OdyinkClientGUI"
	@echo "CUI executables: build/server/OdyinkServer and build/client/OdyinkClient"
	@echo "Runtime data is created in the launch directory; run the server from tui/server and the client from tui/client."
	@echo "Run make -C tui/server help or make -C tui/client help for application targets."
