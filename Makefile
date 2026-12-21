CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
SRC      := $(wildcard src/*.cpp)

socialnet: $(SRC) $(wildcard src/*.h)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)

test: socialnet
	./socialnet --test
demo: socialnet
	./socialnet --demo
bench: socialnet
	mkdir -p results && ./socialnet --benchmark results/benchmark.csv
clean:
	rm -f socialnet socialnet.exe
.PHONY: test demo bench clean
