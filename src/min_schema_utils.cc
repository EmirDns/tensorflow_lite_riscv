// src/min_schema_utils.cc
#include "tensorflow/lite/schema/schema_generated.h"

namespace tflite {

// Minimal replacement for tensorflow/lite/schema/schema_utils.cc
BuiltinOperator GetBuiltinCode(const OperatorCode* op) {
  if (op == nullptr) {
    return BuiltinOperator_PLACEHOLDER_FOR_GREATER_OP_CODES;
  }

  // Use the non-deprecated field if set.
  const auto code = op->builtin_code();
  if (code != BuiltinOperator_PLACEHOLDER_FOR_GREATER_OP_CODES) {
    return code;
  }

  // Very old models (schema v1) may use deprecated_builtin_code (int8_t).
  if (op->version() == 1) {
    const auto dep = op->deprecated_builtin_code();  // int8_t
    if (dep != 0) {  // 0 == NONE
      return static_cast<BuiltinOperator>(dep);
    }
  }

  return BuiltinOperator_PLACEHOLDER_FOR_GREATER_OP_CODES;
}

}  // namespace tflite

