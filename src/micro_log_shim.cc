// src/micro_log_shim.cc
// Minimal no-op logging to satisfy TFLM regardless of how it's referenced.

namespace tflite {

// Namespaced versions (most TFLM code expects these)
void MicroPrintf(const char* /*fmt*/, ...) {
  // no-op
}
void VMicroPrintf(const char* /*fmt*/, void* /*opaque_va_list*/) {
  // no-op
}

}  // namespace tflite

// Global fallbacks in case any file references them without the namespace.
// (Different mangled names, so no ODR conflict.)
void MicroPrintf(const char* /*fmt*/, ...) {
  // no-op
}
void VMicroPrintf(const char* /*fmt*/, void* /*opaque_va_list*/) {
  // no-op
}

// Some kernels call this C hook.
extern "C" void DebugLog(const char* /*s*/) {
  // no-op
}

