CC ?= gcc

CFLAGS := -O2
LDFLAGS :=

OSMO_DIR := third_party/libosmocore
OSMO_BUILD := build/libosmocore
OSMO_LIB := $(OSMO_BUILD)/lib/libosmocore.a
OSMO_FILES := $(shell find "$(OSMO_DIR)" -not -path '*/.*' -type f)
# libosmocore can't build if absolute path has spaces
TMP_SRC := /tmp/osmo_src_link
TMP_BUILD := /tmp/osmo_build

CFLAGS += "-I$(OSMO_BUILD)/include"
LDFLAGS += "-L$(OSMO_BUILD)/lib" -losmocoding -losmocodec -losmogsm -losmocore -ltalloc -lpthread -ldl -lsctp

.PHONY: all plot lib clean tmpclean

all: build/main

plot: build/plot.png

build/plot.png: build/main scripts/simple_ber.py
	python scripts/simple_ber.py

build/main: src/main.c $(OSMO_LIB) | build
	$(CC) -o build/main $(CFLAGS) src/main.c $(LDFLAGS)

echo:
	echo $(OSMO_LIB)
	echo $(TMP_BUILD)/tmp/Makefile

lib: $(OSMO_LIB)

$(OSMO_LIB): $(OSMO_FILES) $(TMP_BUILD)/tmp/Makefile | build
	make -C $(TMP_BUILD)/tmp
	make -C $(TMP_BUILD)/tmp install
	mkdir -p "$(OSMO_BUILD)"
	cp -ru $(TMP_BUILD)/install/* "$(OSMO_BUILD)/"

$(TMP_BUILD)/tmp/Makefile: $(OSMO_DIR)/configure.ac | build
	rm -rf $(TMP_SRC)
	ln -s "$(abspath $(OSMO_DIR))" $(TMP_SRC)
	cd $(TMP_SRC) && autoreconf -fi
	mkdir -p $(TMP_BUILD)/tmp $(TMP_BUILD)/install
	cd $(TMP_BUILD)/tmp && $(TMP_SRC)/configure \
		--prefix=$(TMP_BUILD)/install \
		--enable-static \
		--disable-shared \
		--disable-doxygen \
		--disable-pcsc \
		--disable-libusb \
		--disable-uring

build:
	mkdir build

clean:
	rm -r build
	rm -rf $(TMP_SRC) $(TMP_BUILD)

tmpclean:
	rm -rf $(TMP_SRC) $(TMP_BUILD)
