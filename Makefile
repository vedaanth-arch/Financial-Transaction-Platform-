CXX = g++
SSL := $(shell brew --prefix openssl)
TOOLKIT := $(shell brew --prefix fltk)
FLAGS = -std=c++17 -Wall -Wextra -Wpedantic -pthread -Iinclude -I$(SSL)/include
LIBS = -L$(SSL)/lib -lcrypto
CORE = $(wildcard src/core/*.cpp src/security/*.cpp src/validation/*.cpp)
GUI = $(wildcard src/gui/*.cpp)
HEADERS = include/Startup.hpp $(wildcard include/*/*.hpp)
FLTK = $(shell fltk-config --cxxflags)
LINK = $(shell fltk-config --ldflags)
APP = build/AnchorPay.app
CONTENTS = $(APP)/Contents
EXE = $(CONTENTS)/MacOS/AnchorPay
FRAMEWORKS = $(CONTENTS)/Frameworks
RESOURCES = $(CONTENTS)/Resources

.PHONY: all run test install release
all: $(CONTENTS)/_CodeSignature/CodeResources

build:
	mkdir -p build

build/AnchorPay.icns: packaging/AnchorPay.svg packaging/icon.cpp | build
	mkdir -p build/AnchorPay.iconset
	$(CXX) -std=c++17 $(FLTK) packaging/icon.cpp -o build/icon -lfltk_images $(LINK)
	./build/icon
	iconutil -c icns build/AnchorPay.iconset -o $@

# Bundle only the runtime libraries used by the app. The icon builder stays local.
$(CONTENTS)/_CodeSignature/CodeResources: src/main.cpp $(GUI) $(CORE) $(HEADERS) Makefile packaging/Info.plist build/AnchorPay.icns | build
	mkdir -p $(CONTENTS)/MacOS $(FRAMEWORKS) $(RESOURCES)
	cp packaging/Info.plist $(CONTENTS)/Info.plist
	cp build/AnchorPay.icns $(RESOURCES)/
	cp $(TOOLKIT)/COPYING $(RESOURCES)/FLTK-COPYING.txt
	cp $(SSL)/LICENSE.txt $(RESOURCES)/OpenSSL-LICENSE.txt
	$(CXX) $(FLAGS) $(FLTK) src/main.cpp $(GUI) $(CORE) $(LIBS) $(LINK) -Wl,-headerpad_max_install_names -o $(EXE)
	@set -e; for lib in $$(otool -L $(EXE) | awk '/lib(fltk|crypto)\..*dylib/ {print $$1}'); do \
		name=$$(basename "$$lib"); dest="$(FRAMEWORKS)/$$name"; \
		cp -L "$$lib" "$$dest"; chmod u+w "$$dest"; \
		install_name_tool -id "@loader_path/$$name" "$$dest"; \
		install_name_tool -change "$$lib" "@executable_path/../Frameworks/$$name" $(EXE); \
		codesign --force --sign - "$$dest"; \
	done
	@! otool -L $(EXE) $(FRAMEWORKS)/*.dylib | grep -E '^[[:space:]]+/(opt|usr/local|Users)/'
	codesign --force --sign - $(APP)
	codesign --verify --deep --strict $(APP)

run: all
	open $(APP)

install: all
	@set -e; dir=/Applications; \
	if [ ! -w "$$dir" ]; then dir="$$HOME/Applications"; mkdir -p "$$dir"; fi; \
	target="$$dir/AnchorPay.app"; \
	if [ -e "$$target" ]; then \
		test "$$(plutil -extract CFBundleIdentifier raw "$$target/Contents/Info.plist")" = io.github.vedaanth-arch.AnchorPay || exit 1; \
	fi; \
	ditto $(APP) "$$target"; codesign --verify --deep --strict "$$target"; \
	echo "Installed $$target"

release: all
	ditto -c -k --norsrc --keepParent $(APP) AnchorPay-macOS.zip
	unzip -tq AnchorPay-macOS.zip

build/%: tests/%.cpp $(CORE) $(HEADERS) Makefile | build
	$(CXX) $(FLAGS) $< $(CORE) $(LIBS) -o $@

build/desktop: tests/desktop.cpp $(GUI) $(CORE) $(HEADERS) Makefile | build
	$(CXX) $(FLAGS) $(FLTK) $< $(GUI) $(CORE) $(LIBS) $(LINK) -o $@

test: build/foundation build/transactions build/storage build/desktop
	./build/foundation
	./build/transactions
	./build/storage
	./build/desktop
