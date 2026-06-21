.PHONY: all build clean check

all: build

build:
	@./build-uefi.sh

check:
	@bash -n build-uefi.sh

clean:
	rm -rf build
