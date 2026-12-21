// Social Network Analytics Engine - command line entry point.
#include <cstring>
#include <iostream>
#include <string>

#include "demo.h"
#include "tests.h"

static void usage() {
    std::cout << "Social Network Analytics Engine (DAA open-ended experiment)\n"
                 "usage:\n"
                 "  socialnet --demo                  walk-through of all four modules\n"
                 "  socialnet --test                  run the unit tests\n"
                 "  socialnet --benchmark [file.csv]  time every algorithm (default results/benchmark.csv)\n"
                 "  socialnet --all                   demo, tests and benchmarks\n";
}

int main(int argc, char** argv) {
    if (argc < 2) {
        usage();
        return 0;
    }
    const std::string mode = argv[1];
    const std::string csv = argc > 2 ? argv[2] : "results/benchmark.csv";
    if (mode == "--demo") {
        sn::runDemo();
    } else if (mode == "--test") {
        return sn::runAllTests() == 0 ? 0 : 1;
    } else if (mode == "--benchmark") {
        sn::runBenchmarks(csv);
    } else if (mode == "--all") {
        sn::runDemo();
        int failed = sn::runAllTests();
        sn::runBenchmarks(csv);
        return failed == 0 ? 0 : 1;
    } else {
        usage();
        return 1;
    }
    return 0;
}
