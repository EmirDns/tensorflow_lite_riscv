// src/main.cc
#include <cstdint>
#include <cstddef>
#include <cstring>  // memcpy

#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"

#include "mnist_model.h"

// <<< NEW: include the embedded image >>>
#include "input_int8_seven.h"  // provides: input_int8_seven_bin (unsigned char[]), input_int8_seven_bin_len (unsigned int)

extern "C" volatile unsigned int begin_signature __attribute__((section(".signature")));


// Tensor arena
constexpr int kTensorArenaSize = 130 * 1024;
alignas(16) static uint8_t tensor_arena[kTensorArenaSize];

int main(int /*argc*/, char* /*argv*/[]) {
  // Load model
  const tflite::Model* model = tflite::GetModel(mnist_qat_full_int8_io_tflite);
  if (model->version() != TFLITE_SCHEMA_VERSION) return 42;

  // Op resolver (match your model's ops)
  tflite::MicroMutableOpResolver<5> op_resolver;
  op_resolver.AddReshape();
  op_resolver.AddFullyConnected();
  op_resolver.AddSoftmax();
  op_resolver.AddQuantize();
  op_resolver.AddDequantize();

  // Interpreter
  tflite::MicroInterpreter interpreter(model, op_resolver, tensor_arena, kTensorArenaSize);
  if (interpreter.AllocateTensors() != kTfLiteOk) return 43;

  TfLiteTensor* input  = interpreter.input(0);
  TfLiteTensor* output = interpreter.output(0);

  // Compute flat element count of input tensor
  size_t in_count = 1;
  for (int i = 0; i < input->dims->size; ++i) {
    in_count *= static_cast<size_t>(input->dims->data[i]);
  }

  // Sanity checks for int8 model & image length
  if (input->type != kTfLiteInt8) return 45;  // model not int8 input
  
  if (include_input_int8_seven_bin_len != in_count) return 47;

  std::memcpy(
    input->data.int8,
    reinterpret_cast<const int8_t*>(include_input_int8_seven_bin),
    in_count);

  // Run inference
  if (interpreter.Invoke() != kTfLiteOk) return 44;

  // Argmax over output
  int out_count = 1;
  for (int i = 0; i < output->dims->size; ++i) {
    out_count *= output->dims->data[i];
  }

  int predicted_digit = -1;
  int8_t best = -128;
  for (int i = 0; i < out_count; ++i) {
    const int8_t s = output->data.int8[i];
    if (s > best) { best = s; predicted_digit = i; }
  }

  // Return the predicted digit as the program's exit code
  return predicted_digit;
}

