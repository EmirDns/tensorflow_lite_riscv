#include <cstdint>
#include <cstddef>
#include <cstring>  // memcpy

#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"

#include "mnist_model.h"
#include "input_int8_two.h"  // include_input_int8_x_bin, include_input_int8_x_bin_len

// Signature buffer (placed via linker in .signature)
extern "C" volatile uint32_t begin_signature __attribute__((section(".signature")));

extern "C" {
  __attribute__((aligned(8), used, section(".tohost")))
  volatile uint64_t tohost;

  __attribute__((aligned(8), used, section(".tohost")))
  volatile uint64_t fromhost;
}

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

  // Basic checks (keep it simple)
  if (input->type != kTfLiteInt8) return 45;
  if (include_input_int8_two_bin_len != in_count) return 47;

  // Copy test image into input tensor
  std::memcpy(
      input->data.int8,
      reinterpret_cast<const int8_t*>(include_input_int8_two_bin),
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

  // --- Write result to .signature (two 32-bit words) ---
  // [0] = 0xC0DECAFE (done marker)
  // [1] = predicted digit (0..9)
  volatile uint32_t* sig = &begin_signature;
  sig[0] = 0xC0DECAFEu;
  sig[1] = static_cast<uint32_t>(predicted_digit);

  // --- Tell Spike to exit via HTIF ---
  // Any non-zero write to `tohost` ends the simulation.
  // tohost = 1;

  // Park (Spike will terminate, so this never matters)
  for (;;) {}
}

