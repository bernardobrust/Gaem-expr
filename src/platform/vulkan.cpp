#include <vulkan/vulkan.h>

namespace platform::vulkan
{

auto
print_gpu() -> bool
{
  VkApplicationInfo application_info{};
  application_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  application_info.pApplicationName = "Gaem-expr";
  application_info.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
  application_info.pEngineName = "Gaem-expr";
  application_info.engineVersion = VK_MAKE_VERSION(0, 1, 0);
  application_info.apiVersion = VK_API_VERSION_1_0;

  VkInstanceCreateInfo instance_info{};
  instance_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  instance_info.pApplicationInfo = &application_info;

  VkInstance instance = VK_NULL_HANDLE;
  VkResult result = vkCreateInstance(&instance_info, nullptr, &instance);
  if (result != VK_SUCCESS) {
    std::print(stderr, "Vulkan: vkCreateInstance failed ({})\n", (int)result);
    return false;
  }

  u32 device_count = 0;
  result = vkEnumeratePhysicalDevices(instance, &device_count, nullptr);
  if (result != VK_SUCCESS || device_count == 0) {
    std::print(stderr, "Vulkan: no physical devices found ({})\n", (int)result);
    vkDestroyInstance(instance, nullptr);
    return false;
  }

  VkPhysicalDevice* devices = new VkPhysicalDevice[device_count];
  result = vkEnumeratePhysicalDevices(instance, &device_count, devices);
  if (result != VK_SUCCESS) {
    std::print(stderr, "Vulkan: device enumeration failed ({})\n", (int)result);
    delete[] devices;
    vkDestroyInstance(instance, nullptr);
    return false;
  }

  for (u32 i = 0; i < device_count; ++i) {
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(devices[i], &properties);
    std::print("Vulkan GPU {}: {}\n", i, properties.deviceName);
  }

  delete[] devices;
  vkDestroyInstance(instance, nullptr);
  return true;
}

}
