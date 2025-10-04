APP      := tflm_mnist_bare32
BUILD    := build_bare32

RISCV32_PREFIX ?= riscv-none-elf-

CXX     := $(RISCV32_PREFIX)g++
CC      := $(RISCV32_PREFIX)gcc
AR      := $(RISCV32_PREFIX)ar
OBJDUMP := $(RISCV32_PREFIX)objdump
SIZE    := $(RISCV32_PREFIX)size
NM      := $(RISCV32_PREFIX)nm
READELF := $(RISCV32_PREFIX)readelf

ISAFLAGS := -march=rv32i -mabi=ilp32

COMMON_CXXFLAGS := -Os -g -ffunction-sections -fdata-sections -std=c++17 \
                   -ffreestanding -fno-exceptions -fno-rtti \
                   -fno-unwind-tables -fno-asynchronous-unwind-tables \
                   -DTF_LITE_USE_GLOBAL_CMATH_FUNCTIONS \
                   -MMD -MP
# (Optional) avoid sized delete calls; not required, but can reduce surprises
# COMMON_CXXFLAGS += -fno-sized-deallocation
CXXFLAGS := $(ISAFLAGS) $(COMMON_CXXFLAGS)

CFLAGS   := $(ISAFLAGS) -Os -g -ffunction-sections -fdata-sections \
            -ffreestanding -MMD -MP

CPPFLAGS := -Iinclude \
            -Itflm-tree \
            -Itflm-tree/tensorflow \
            -Itflm-tree/tensorflow/lite \
            -Itflm-tree/tensorflow/lite/micro \
            -Itflm-tree/tensorflow/lite/schema \
            -Itflm-tree/third_party \
            -Itflm-tree/third_party/flatbuffers/include \
            -Itflm-tree/third_party/gemmlowp \
            -Itflm-tree/third_party/ruy \
            -Isrc

# ---------------------------- LINKER CHANGES ----------------------------
# was: -nostdlib
# now: -nostartfiles (keep your custom startup, allow standard libs)
# add specs for tiny libc and no-OS stubs
LDFLAGS := $(ISAFLAGS) -nostartfiles -Wl,--gc-sections \
           -Wl,-Map,$(BUILD)/$(APP).map -T linker.ld \
           --specs=nano.specs --specs=nosys.specs

# Put libs at the END of the link line, wrapped in a group for order robustness
# (libm needs __errno from -lc; sized delete, etc. come from -lsupc++/-lstdc++; builtins from -lgcc)
LDLIBS  := -Wl,--start-group -lc -lm -lstdc++ -lsupc++ -lgcc -Wl,--end-group
# -----------------------------------------------------------------------

RUNTIME_SRCS := \
  src/startup.S \

APP_SRCS := \
  src/main.cc \
  src/micro_log_shim.cc \
  src/error_reporter_shim.cc \
  src/min_schema_utils.cc \
  src/fc_qrange_shims.cc \
  src/activation_utils.cc \
  src/syscalls_shim.cc

TFLM_SRCS := \
  tflm-tree/tensorflow/lite/core/c/common.cc \
  tflm-tree/tensorflow/lite/core/api/flatbuffer_conversions.cc \
  tflm-tree/tensorflow/lite/core/api/tensor_utils.cc \
  tflm-tree/tensorflow/lite/kernels/internal/common.cc \
  tflm-tree/tensorflow/lite/kernels/internal/portable_tensor_utils.cc \
  tflm-tree/tensorflow/lite/kernels/internal/quantization_util.cc \
  tflm-tree/tensorflow/lite/micro/arena_allocator/non_persistent_arena_buffer_allocator.cc \
  tflm-tree/tensorflow/lite/micro/arena_allocator/persistent_arena_buffer_allocator.cc \
  tflm-tree/tensorflow/lite/micro/arena_allocator/recording_single_arena_buffer_allocator.cc \
  tflm-tree/tensorflow/lite/micro/arena_allocator/single_arena_buffer_allocator.cc \
  tflm-tree/tensorflow/lite/micro/flatbuffer_utils.cc \
  tflm-tree/tensorflow/lite/micro/hexdump.cc \
  tflm-tree/tensorflow/lite/micro/memory_helpers.cc \
  tflm-tree/tensorflow/lite/micro/memory_planner/greedy_memory_planner.cc \
  tflm-tree/tensorflow/lite/micro/memory_planner/linear_memory_planner.cc \
  tflm-tree/tensorflow/lite/micro/memory_planner/non_persistent_buffer_planner_shim.cc \
  tflm-tree/tensorflow/lite/micro/micro_allocation_info.cc \
  tflm-tree/tensorflow/lite/micro/micro_allocator.cc \
  tflm-tree/tensorflow/lite/micro/micro_context.cc \
  tflm-tree/tensorflow/lite/micro/micro_interpreter.cc \
  tflm-tree/tensorflow/lite/micro/micro_interpreter_context.cc \
  tflm-tree/tensorflow/lite/micro/micro_interpreter_graph.cc \
  tflm-tree/tensorflow/lite/micro/micro_op_resolver.cc \
  tflm-tree/tensorflow/lite/micro/micro_profiler.cc \
  tflm-tree/tensorflow/lite/micro/micro_resource_variable.cc \
  tflm-tree/tensorflow/lite/micro/micro_time.cc \
  tflm-tree/tensorflow/lite/micro/micro_utils.cc \
  tflm-tree/tensorflow/lite/micro/recording_micro_allocator.cc \
  tflm-tree/tensorflow/lite/micro/system_setup.cc \
  tflm-tree/tensorflow/lite/micro/tflite_bridge/flatbuffer_conversions_bridge.cc \
  tflm-tree/tensorflow/lite/micro/tflite_bridge/micro_error_reporter.cc \
  tflm-tree/tensorflow/lite/micro/kernels/dequantize.cc \
  tflm-tree/tensorflow/lite/micro/kernels/dequantize_common.cc \
  tflm-tree/tensorflow/lite/micro/kernels/fully_connected.cc \
  tflm-tree/tensorflow/lite/micro/kernels/fully_connected_common.cc \
  tflm-tree/tensorflow/lite/micro/kernels/kernel_util.cc \
  tflm-tree/tensorflow/lite/micro/kernels/quantize.cc \
  tflm-tree/tensorflow/lite/micro/kernels/quantize_common.cc \
  tflm-tree/tensorflow/lite/micro/kernels/reshape.cc \
  tflm-tree/tensorflow/lite/micro/kernels/reshape_common.cc \
  tflm-tree/tensorflow/lite/micro/kernels/softmax.cc \
  tflm-tree/tensorflow/lite/micro/kernels/softmax_common.cc

SRCS := $(RUNTIME_SRCS) $(APP_SRCS) $(TFLM_SRCS)

OBJS := \
  $(patsubst %.cc,$(BUILD)/%.cc.o,$(filter %.cc,$(SRCS))) \
  $(patsubst %.cpp,$(BUILD)/%.cpp.o,$(filter %.cpp,$(SRCS))) \
  $(patsubst %.c,$(BUILD)/%.c.o,$(filter %.c,$(SRCS))) \
  $(patsubst %.S,$(BUILD)/%.S.o,$(filter %.S,$(SRCS)))

DEPS := $(OBJS:.o=.d)

.PHONY: all clean run spike size file nm dump-sections dump-syms dump-headers
all: $(BUILD)/$(APP).elf

$(BUILD):
	@mkdir -p $(BUILD)

$(BUILD)/%.cc.o: %.cc | $(BUILD)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(BUILD)/%.cpp.o: %.cpp | $(BUILD)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

$(BUILD)/%.c.o: %.c | $(BUILD)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(BUILD)/%.S.o: %.S | $(BUILD)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# IMPORTANT: link with g++ and put libs at the end
$(BUILD)/$(APP).elf: $(OBJS) linker.ld | $(BUILD)
	$(CXX) $(LDFLAGS) $(OBJS) -o $@ $(LDLIBS)
	$(SIZE) $@

run: $(BUILD)/$(APP).elf
	spike $<

spike: run

size: $(BUILD)/$(APP).elf
	$(SIZE) $<

file: $(BUILD)/$(APP).elf
	file $<

nm: $(BUILD)/$(APP).elf
	$(NM) --print-size --size-sort -r $< | tail -n 50

dump-sections: $(BUILD)/$(APP).elf
	$(READELF) -SW $<

dump-syms: $(BUILD)/$(APP).elf
	$(READELF) -sW $< | head -n 100

dump-headers: $(BUILD)/$(APP).elf
	$(READELF) -h $<

clean:
	rm -rf $(BUILD)

-include $(DEPS)

