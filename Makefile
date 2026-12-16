.PHONY: all clean test

all:
	cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain.cmake
	cmake --build build --target subsdk9_meta -j

clean:
	rm -rf build

test:
	./tests/run_tests.sh
