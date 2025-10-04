// src/error_reporter_shim.cc
#include "tensorflow/lite/core/api/error_reporter.h"
#include <cstdarg>

namespace tflite {

// Provide the out-of-line varargs wrapper that some code links against.
int ErrorReporter::Report(const char* format, ...) {
  va_list args;
  va_start(args, format);
  // Call the virtual overload implemented by MicroErrorReporter, etc.
  int ret = this->Report(format, args);
  va_end(args);
  return ret;
}

}  // namespace tflite

