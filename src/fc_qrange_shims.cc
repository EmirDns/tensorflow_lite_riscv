// src/fc_qrange_shims.cc  (minimal, self-contained, no recursion)
#include "tensorflow/lite/c/common.h"
#include "tensorflow/lite/c/builtin_op_data.h"  // <-- defines TfLiteFusedActivation + kTfLiteAct*
#include <cstdint>

namespace tflite {

// Per-tensor real multiplier: (input_scale * filter_scale) / output_scale.
TfLiteStatus GetQuantizedConvolutionMultipler(TfLiteContext* /*context*/,
                                              const TfLiteTensor* input,
                                              const TfLiteTensor* filter,
                                              const TfLiteTensor* /*bias*/,
                                              TfLiteTensor* output,
                                              double* multiplier) {
  const float in_s  = input->params.scale;
  const float fil_s = filter->params.scale;
  const float out_s = output->params.scale;
  if (in_s <= 0.f || fil_s <= 0.f || out_s <= 0.f) return kTfLiteError;
  *multiplier = static_cast<double>(in_s) * static_cast<double>(fil_s) /
                static_cast<double>(out_s);
  return kTfLiteOk;
}

// Compute activation clamp range in the output tensor's quantized domain.
// Exactly one signature (…, long*, long*) to match your callers.
TfLiteStatus CalculateActivationRangeQuantized(TfLiteContext* /*context*/,
                                               TfLiteFusedActivation activation,
                                               TfLiteTensor* output,
                                               long* act_min,
                                               long* act_max) {
  int32_t qmin, qmax;
  if (output->type == kTfLiteInt8)      { qmin = -128; qmax = 127; }
  else if (output->type == kTfLiteUInt8){ qmin =    0; qmax = 255; }
  else {
    if (act_min) *act_min = -128;
    if (act_max) *act_max = 127;
    return kTfLiteOk;
  }

  const float   s  = output->params.scale;
  const int32_t zp = output->params.zero_point;

  auto clamp = [&](int32_t v) -> int32_t {
    return v < qmin ? qmin : (v > qmax ? qmax : v);
  };
  auto q = [&](float x) -> int32_t {
    // q = zp + round(x/s)  (integer rounding, no libm)
    const float r = x / s;
    const int32_t ri = (r >= 0.f) ? static_cast<int32_t>(r + 0.5f)
                                  : static_cast<int32_t>(r - 0.5f);
    return zp + ri;
  };

  int32_t lo = qmin, hi = qmax;
  switch (activation) {
    case kTfLiteActRelu:
      lo = clamp(q(0.f));  hi = qmax;            break;
    case kTfLiteActRelu6:
      lo = clamp(q(0.f));  hi = clamp(q(6.f));   break;
    case kTfLiteActReluN1To1: {
      const int32_t a = clamp(q(-1.f));
      const int32_t b = clamp(q( 1.f));
      if (a <= b) { lo = a; hi = b; } else { lo = b; hi = a; }
      break;
    }
    case kTfLiteActNone:
    default:
      lo = qmin; hi = qmax;                       break;
  }

  if (act_min) *act_min = static_cast<long>(lo);
  if (act_max) *act_max = static_cast<long>(hi);
  return kTfLiteOk;
}

}  // namespace tflite

