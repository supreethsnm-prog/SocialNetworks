// tests.h - self-contained unit tests (no external framework).
#pragma once

namespace sn {

// Runs every module's unit tests, prints a per-module summary and returns the
// number of failed checks (0 = all passed).
int runAllTests();

}  // namespace sn
