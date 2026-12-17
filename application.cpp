#include <SDL3/SDL_init.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_vulkan.h>
#include <volk.h>
#include <vulkan/vulkan_core.h>

#include <iostream>
#include <vector>

#include "application.hpp"

void Application::showError(std::string err) {
	std::cout << err << std::endl;
}

VKAPI_ATTR VkBool32 VKAPI_CALL Application::debugCallback(
	VkDebugUtilsMessageSeverityFlagBitsEXT message_severity,
	VkDebugUtilsMessageTypeFlagsEXT message_type,
	const VkDebugUtilsMessengerCallbackDataEXT* p_callback_data,
	void* p_user_data) {
	if (message_severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
		std::cerr << "Validation layer: " << p_callback_data->pMessage
				  << std::endl;
	}

	return VK_FALSE;
}

bool Application::createVulkanInstance() {
	if (volkInitialize() != VK_SUCCESS) {
		showError("Error initializing Volk");
		return false;
	}

	VkApplicationInfo app_info{
		.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
		.pEngineName = nullptr,
		.engineVersion = 0,
		.apiVersion = VK_API_VERSION_1_4,
	};

	uint32_t extension_count = 0;
	const char* const* extensions =
		SDL_Vulkan_GetInstanceExtensions(&extension_count);
	std::vector<const char*> required_extensions(extensions,
												 extensions + extension_count);
	required_extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

	std::vector<const char*> requested_layers{
		"VK_LAYER_KHRONOS_validation",
	};

	VkDebugUtilsMessengerCreateInfoEXT debug_info{
		.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
		.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
						   VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
						   VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT |
						   VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT,
		.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
					   VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
		.pfnUserCallback = debugCallback,
	};

	VkInstanceCreateInfo instance_create_info{
		.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
		.pNext = &debug_info,
		.pApplicationInfo = &app_info,
		.enabledLayerCount = static_cast<uint32_t>(requested_layers.size()),
		.ppEnabledLayerNames = requested_layers.data(),
		.enabledExtensionCount =
			static_cast<uint32_t>(required_extensions.size()),
		.ppEnabledExtensionNames = required_extensions.data(),
	};

	if (vkCreateInstance(&instance_create_info, nullptr, &vk_instance) !=
		VK_SUCCESS) {
		return false;
	}

	volkLoadInstance(vk_instance);
	return true;
}

bool Application::createSurface() {
	if (!SDL_Vulkan_CreateSurface(window, vk_instance, nullptr, &surface)) {
		return false;
	}

	return true;
}

bool Application::findPhysicalDevice() {
	uint32_t physical_device_count = 0;
	vkEnumeratePhysicalDevices(vk_instance, &physical_device_count, nullptr);
	std::vector<VkPhysicalDevice> physical_devices(physical_device_count);
	vkEnumeratePhysicalDevices(vk_instance, &physical_device_count,
							   physical_devices.data());

	if (physical_device_count) {
		physical_device = physical_devices[0];

		for (auto& device : physical_devices) {
			VkPhysicalDeviceProperties properties;
			vkGetPhysicalDeviceProperties(device, &properties);

			if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
				physical_device = device;
				break;
			}
		}
	}

	if (!physical_device) {
		return false;
	}

	return true;
}

bool Application::findGraphicsQueue() {
	uint32_t queue_family_count = 0;
	vkGetPhysicalDeviceQueueFamilyProperties2(physical_device,
											  &queue_family_count, nullptr);
	std::vector<VkQueueFamilyProperties2> queue_family_properties(
		queue_family_count,
		{.sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2});
	vkGetPhysicalDeviceQueueFamilyProperties2(
		physical_device, &queue_family_count, queue_family_properties.data());

	for (size_t curr_family_idx = 0;
		 curr_family_idx < queue_family_properties.size(); ++curr_family_idx) {
		VkBool32 has_present_support = VK_FALSE;
		vkGetPhysicalDeviceSurfaceSupportKHR(physical_device, curr_family_idx,
											 surface, &has_present_support);

		if (queue_family_properties[curr_family_idx]
					.queueFamilyProperties.queueFlags &
				VK_QUEUE_GRAPHICS_BIT &&
			has_present_support) {
			graphics_queue_family_idx = curr_family_idx;
			return true;
		}
	}

	return false;
}

bool Application::createDevice() {
	VkPhysicalDeviceVulkan14Features supported_features_14{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
		.pNext = nullptr,
	};
	VkPhysicalDeviceVulkan13Features supported_features_13{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
		.pNext = &supported_features_14,
	};
	VkPhysicalDeviceVulkan12Features supported_features_12{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
		.pNext = &supported_features_13,
	};
	VkPhysicalDeviceFeatures2 supported_features{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
		.pNext = &supported_features_12,
	};

	if (!supported_features_13.dynamicRendering ||
		!supported_features_13.synchronization2 ||
		!supported_features_12.timelineSemaphore) {
		showError("Physical device doesn't meet the feature requirements");
		return false;
	}

	VkPhysicalDeviceVulkan14Features features_14{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES,
		.pNext = nullptr,
	};
	VkPhysicalDeviceVulkan13Features features_13{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
		.pNext = &features_14,
		.synchronization2 = VK_TRUE,
		.dynamicRendering = VK_TRUE,
	};
	VkPhysicalDeviceVulkan12Features features_12{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
		.pNext = &features_13,
		.timelineSemaphore = VK_TRUE,
	};
	VkPhysicalDeviceFeatures2 features{
		.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
		.pNext = &features_12,
	};

	std::vector<float> queue_priorities{1.0f};
	VkDeviceQueueCreateInfo graphics_queue_create_info{
		.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
		.queueFamilyIndex = graphics_queue_family_idx,
		.queueCount = 1,
		.pQueuePriorities = queue_priorities.data(),
	};

	const std::vector<const char*> device_extensions{
		VK_KHR_SWAPCHAIN_EXTENSION_NAME};

	VkDeviceCreateInfo device_create_info{
		.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
		.pNext = &features,
		.queueCreateInfoCount = 1,
		.pQueueCreateInfos = &graphics_queue_create_info,
		.enabledExtensionCount =
			static_cast<uint32_t>(device_extensions.size()),
		.ppEnabledExtensionNames = device_extensions.data(),
		.pEnabledFeatures = nullptr,
	};

	if (vkCreateDevice(physical_device, &device_create_info, nullptr,
					   &device) != VK_SUCCESS) {
		return false;
	}

	vkGetDeviceQueue(device, graphics_queue_family_idx, 0, &graphics_queue);
	if (!graphics_queue) {
		showError("Couldn't get the graphics queue");
		return false;
	}

	return true;
}

bool Application::initializeVulkan() {
	if (!createVulkanInstance()) {
		showError("Couldn't create a VkInstance");
		return false;
	}

	if (!createSurface()) {
		showError("Couldn't create a VkSurface");
		return false;
	}

	if (!findPhysicalDevice()) {
		showError("Unable to find an appropriate physical device");
		return false;
	}

	if (!findGraphicsQueue()) {
		showError("Unable to find a compatible graphics queue");
		return false;
	}

	if (!createDevice()) {
		showError("Couldn't create the logical GPU device");
		return false;
	}

	return true;
}

bool Application::initialize() {
	if (SDL_InitSubSystem(SDL_INIT_VIDEO)) {
		window = SDL_CreateWindow("VkCpp", width, height,
								  SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);

		if (!window) {
			showError("Error creating window");
			return false;
		}

		if (!initializeVulkan()) {
			return false;
		}
	} else {
		showError("Unable to initialize SDL3");
		return false;
	}

	return true;
}

void Application::run() {
	running = true;

	while (running) {
		SDL_Event event(0);
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_EVENT_QUIT) {
				running = false;
			} else if (event.type == SDL_EVENT_WINDOW_RESIZED) {
				width = event.window.data1;
				height = event.window.data2;
			}
		}
		render();
	}
}

void Application::shutdown() {
	if (vk_instance) {
		vkDestroyInstance(vk_instance, nullptr);
	}
	volkFinalize();

	if (window) {
		SDL_DestroyWindow(window);
	}
	SDL_Quit();
}
