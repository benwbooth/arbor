#include "ben_common.hpp"

bool VulkanLoader__is_ready(const VulkanLoader& self) {
  BEN_TRACE_FN("VulkanLoader__is_ready", "/home/ben/src/benos/benlang/stdlib/vulkan.ben", 2581);
  BEN_TRACE_LINE(2582);
  return self.ready;
}

ben::String VulkanLoader__query_gpu_name(const VulkanLoader& self) {
  BEN_TRACE_FN("VulkanLoader__query_gpu_name", "/home/ben/src/benos/benlang/stdlib/vulkan.ben", 2584);
  BEN_TRACE_LINE(2585);
  return vulkan__gpu_device_name();
}

