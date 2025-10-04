// src/activation_utils.cc
#include <math.h>
#include <cstdint>
#include <limits>
#include "tensorflow/lite/c/common.h"
#include "tensorflow/lite/c/builtin_op_data.h"  // TfLiteFusedActivation

namespace tflite {

// Çıkış tensörünün quantized aralığını al
static inline void GetQminQmax(const TfLiteTensor* output, int& qmin, int& qmax) {
  switch (output->type) {
    case kTfLiteInt8:   qmin = -128; qmax = 127;  break;
    case kTfLiteUInt8:  qmin =    0; qmax = 255;  break;
    default:            qmin = std::numeric_limits<int>::min();
                        qmax = std::numeric_limits<int>::max(); break;
  }
}

// Float değeri (scale/zero_point’e göre) quantize edip clamp et
static inline int QuantizeClamp(float f, const TfLiteTensor* out) {
  const float inv_scale = 1.0f / out->params.scale;
  long q = static_cast<long>(lroundf(f * inv_scale) + out->params.zero_point);
  int qmin, qmax; GetQminQmax(out, qmin, qmax);
  if (q < qmin) q = qmin;
  if (q > qmax) q = qmax;
  return static_cast<int>(q);
}

// *** TEK TANIM ***
// Not: RV32 ilp32’de int32_t == int, bu yüzden ikinci bir int32_t* overload’ı yazmak redefinition olur.
TfLiteStatus CalculateActivationRangeQuantized(TfLiteContext* /*context*/,
    TfLiteFusedActivation activation, TfLiteTensor* output,
    int* act_min, int* act_max) {

  int qmin, qmax; GetQminQmax(output, qmin, qmax);

  switch (activation) {
    case kTfLiteActNone:
      *act_min = qmin; *act_max = qmax; break;

    case kTfLiteActRelu: {
      const int z = QuantizeClamp(0.0f, output);
      *act_min = z; *act_max = qmax; break;
    }

    case kTfLiteActRelu6: {
      const int z  = QuantizeClamp(0.0f, output);
      const int s6 = QuantizeClamp(6.0f, output);
      *act_min = z; *act_max = s6; break;
    }

    case kTfLiteActReluN1To1: {
      const int n1 = QuantizeClamp(-1.0f, output);
      const int p1 = QuantizeClamp( 1.0f, output);
      *act_min = n1; *act_max = p1; break;
    }

    default:
      *act_min = qmin; *act_max = qmax; break;
  }
  return kTfLiteOk;
}

}  // namespace tflite

