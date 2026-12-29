# make && sudo make install   (/usr に入れるとき)
# make install PREFIX=~/.local (自分だけに入れるとき。README を参照)
PREFIX ?= /usr
DATADIR = $(PREFIX)/share/omakana
CXXFLAGS ?= -O2
CARGO ?= cargo
FCITX_CFLAGS := $(shell pkg-config --cflags Fcitx5Core)
FCITX_LIBS := $(shell pkg-config --libs Fcitx5Core)

SOURCES = $(wildcard src/*.cpp)
OBJECTS = $(SOURCES:src/%.cpp=build/%.o)
RUST = target/release/libomakana.a

all: build/libomakana.so

$(RUST): $(wildcard core/src/*.rs engine/src/*.rs ffi/src/*.rs core/Cargo.toml engine/Cargo.toml ffi/Cargo.toml) Cargo.toml data/english_words.txt
	$(CARGO) build --release --locked --package omakana-ffi
	@touch $@

build/%.o: src/%.cpp $(wildcard src/*.h) Makefile
	@mkdir -p build
	$(CXX) -std=c++20 -fPIC -fvisibility=hidden -Wall -Wextra $(CPPFLAGS) $(CXXFLAGS) $(FCITX_CFLAGS) \
	  -DOMAKANA_DATADIR='"$(DATADIR)"' -c $< -o $@

build/libomakana.so: $(OBJECTS) $(RUST)
	$(CXX) -shared $(LDFLAGS) -Wl,--exclude-libs,ALL -o $@ $(OBJECTS) $(RUST) $(FCITX_LIBS)

check:
	$(CARGO) test --locked --workspace
	tests/install.sh
	python3 tests/cli.py

build/model_test: tests/model_test.cpp build/zenz.o $(RUST)
	$(CXX) -std=c++20 $(CXXFLAGS) $< build/zenz.o $(RUST) -o $@

# make check-model MODEL=path/to/model.gguf
check-model: all build/model_test
	build/model_test $(MODEL) tests/golden.tsv
	tests/e2e.sh $(MODEL)

install: all
	install -Dm755 build/libomakana.so $(DESTDIR)$(PREFIX)/lib/fcitx5/libomakana.so
	install -Dm644 assets/omakana-addon.conf $(DESTDIR)$(PREFIX)/share/fcitx5/addon/omakana.conf
	install -Dm644 assets/omakana-im.conf $(DESTDIR)$(PREFIX)/share/fcitx5/inputmethod/omakana.conf
	install -Dm644 assets/omakana.svg $(DESTDIR)$(PREFIX)/share/icons/hicolor/scalable/apps/omakana.svg
	install -Dm644 -t $(DESTDIR)$(DATADIR) data/loanwords.tsv data/homophones.tsv
	install -Dm755 scripts/omakana $(DESTDIR)$(PREFIX)/bin/omakana

clean:
	rm -rf build target

.PHONY: all check check-model install clean
