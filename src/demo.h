// demo.h - end-to-end demo and benchmark drivers.
#pragma once

#include <string>

namespace sn {

// Prints a readable walk-through of all four modules on a small network.
void runDemo();

// Times every algorithm for growing input sizes, prints the tables and writes
// one CSV row per measurement (experiment,algorithm,n,time_ms,extra).
void runBenchmarks(const std::string& csvPath);

}  // namespace sn
