#include <SDL3/SDL_main.h>
#include <SDL3/SDL_vulkan.h>

#include <string>
#include <vulkan/vulkan.hpp>

class Application {
	bool running = false;
	float width = 720;
	float height = 720;
	SDL_Window* window = nullptr;
	VkInstance vk_instance = nullptr;
	VkPhysicalDevice physical_device = nullptr;
	VkDevice device = nullptr;
	VkSurfaceKHR surface = nullptr;
	uint32_t graphics_queue_family_idx = UINT32_MAX;
	VkQueue graphics_queue = nullptr;
	// VmaAllocator vma_allocator;

	void showError(std::string);
	static VKAPI_ATTR VkBool32 VKAPI_CALL
	debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT message_severity,
				  VkDebugUtilsMessageTypeFlagsEXT message_type,
				  const VkDebugUtilsMessengerCallbackDataEXT* p_callback_data,
				  void* p_user_data);
	bool createVulkanInstance();
	bool createSurface();
	bool findPhysicalDevice();
	bool findGraphicsQueue();
	bool createDevice();
	bool initializeVulkan();

  public:
	bool initialize();
	void run();
	void render();
	void shutdown();
};
