// src/fc_qrange_shims.cc
#include "tensorflow/lite/c/common.h"
#include "tensorflow/lite/micro/kernels/kernel_util.h"  // declares int32_t version
#include <cstdint>

namespace tflite {

// Older TFLM uses a misspelled helper name. Provide it here.
// Compute per-tensor real multiplier: (input_scale * filter_scale) / output_scale.
TfLiteStatus GetQuantizedConvolutionMultipler(TfLiteContext* /*context*/,
                                              const TfLiteTensor* input,
                                              const TfLiteTensor* filter,
                                              const TfLiteTensor* /*bias*/,
                                              TfLiteTensor* output,
                                              double* multiplier) {
  const float in_s  = input->params.scale;
  const float fil_s = filter->params.scale;
  const float out_s = output->params.scale;
  if (in_s <= 0.f || fil_s <= 0.f || out_s <= 0.f) {
    return kTfLiteError;
  }
  *multiplier = static_cast<double>(in_s) * static_cast<double>(fil_s) /
                static_cast<double>(out_s);
  return kTfLiteOk;
}

// Your toolchain’s ABI prints the signature with 'long*'. Provide an overload
// and forward to the implementation that uses int32_t*.
extern TfLiteStatus CalculateActivationRangeQuantized(
    TfLiteContext* context, TfLiteFusedActivation activation,
    TfLiteTensor* output, int32_t* act_min, int32_t* act_max);

TfLiteStatus CalculateActivationRangeQuantized(
    TfLiteContext* context, TfLiteFusedActivation activation,
    TfLiteTensor* output, long* act_min, long* act_max) {
  int32_t mi = 0, ma = 0;
  TfLiteStatus s =
      CalculateActivationRangeQuantized(context, activation, output, &mi, &ma);
  if (act_min) *act_min = static_cast<long>(mi);
  if (act_max) *act_max = static_cast<long>(ma);
  return s;
}

}  // namespace tflite

