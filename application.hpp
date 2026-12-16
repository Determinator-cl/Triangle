#include <SDL3/SDL_main.h>
#include <SDL3/SDL_vulkan.h>

#include <string>
#include <vulkan/vulkan.hpp>

class Application {
	bool running;
	float width = 720;
	float height = 720;
	SDL_Window* window;
	VkInstance vk_instance;
	VkPhysicalDevice physical_device;
	VkDevice device;
	VkSurfaceKHR surface;
	// VmaAllocator vma_allocator;

	void showError(std::string);
	static VKAPI_ATTR VkBool32 VKAPI_CALL
	debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT message_severity,
				  VkDebugUtilsMessageTypeFlagsEXT message_type,
				  const VkDebugUtilsMessengerCallbackDataEXT* p_callback_data,
				  void* p_user_data);
	bool createVulkanInstance();
	bool createSurface();
	VkPhysicalDevice findPhysicalDevice();
	bool initializeVulkan();

  public:
	bool initialize();
	void run();
	void render();
	void shutdown();
};
