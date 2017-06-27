/*
 * YaGL: Vulkan API
 *
 * Copyright (c) 2000 - 2017 Samsung Electronics Co., Ltd. All rights reserved.
 *
 * Contact:
 * Vasily Ulyanov <v.ulyanov@samsung.com>
 * Vladislav Andresov <v.andresov@partner.samsung.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */

#include "yagl_vk_driver.h"
#include "yagl_dyn_lib.h"
#include "yagl_process.h"
#include "yagl_thread.h"
#include "yagl_log.h"

#if defined(CONFIG_LINUX)
#define LIBVK_IMAGE_NAME "libvulkan.so.1"
#elif defined(CONFIG_WIN32)

/*
 * FIXME It seems that windows.h also defines CreateSemaphore and CreateEvent
 * so eventually they get resolved with '*A' suffix. Work it around by
 * undefining them.
 */

#ifdef CreateSemaphore
#undef CreateSemaphore
#endif

#ifdef CreateEvent
#undef CreateEvent
#endif

#define LIBVK_IMAGE_NAME "vulkan-1.dll"
#else
#define LIBVK_IMAGE_NAME NULL
#endif

#define YAGL_VK_GET_EXPORTED_SYM(driver, sym) \
    yagl_dyn_lib_get_sym((driver)->dyn_lib, sym)

#define YAGL_VK_GET_GLOBAL_SYM(driver, sym) \
    (driver)->GetInstanceProcAddr(NULL, sym)

#define YAGL_VK_GET_INSTANCE_SYM(driver, sym) \
    (driver)->GetInstanceProcAddr((driver)->instance, sym)

#define YAGL_VK_GET_DEVICE_SYM(driver, sym) \
    (driver)->GetDeviceProcAddr((driver)->device, sym)

#define YAGL_VK_GET_SYM(driver, func, sym, type) \
    do { \
        typeof(driver) _d = driver; \
        _d->func = (PFN_vk ## func)YAGL_VK_GET_ ## type ## _SYM(_d, #sym); \
        if (!_d->func) { \
            YAGL_LOG_ERROR("Unable to get symbol \"%s\": %s", #sym); \
            goto fail; \
        } \
        YAGL_LOG_DEBUG("%s: %p", #sym, (void *)_d->func); \
    } while (0)

#define YAGL_VK_CHECK(expr) \
    do { \
        VkResult res = driver->expr; \
        if (res != VK_SUCCESS) { \
            YAGL_LOG_ERROR("Error %d vk" # expr, (int)res); \
            goto fail; \
        } \
    } while (0)

static int yagl_vk_driver_init(struct yagl_vk_driver *driver)
{
    uint32_t i, j, num_pdevs, num_families;
    VkPhysicalDevice *pdevs = NULL;
    VkQueueFamilyProperties *families = NULL;

    VkInstanceCreateInfo instance_info = {
        VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        NULL,
        0,
        &(VkApplicationInfo) {
            VK_STRUCTURE_TYPE_APPLICATION_INFO,
            NULL,
            "YaGL Vulkan API driver",
            VK_MAKE_VERSION(1, 0, 0),
            "yagl/vkdrv",
            VK_MAKE_VERSION(1, 0, 0),
            VK_MAKE_VERSION(1, 0, 0),
        },
        0,
        NULL,
        0,
        NULL,
    };

    VkDeviceCreateInfo device_info = (VkDeviceCreateInfo) {
        VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        NULL,
        0,
        1, /* FIXME hardcoded queue info */
        &(VkDeviceQueueCreateInfo) {
            VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            NULL,
            0,
            0,
            1,
            (float[]){ 1.0f },
        },
        0,
        NULL,
        0,
        NULL,
        NULL
    };

    VkCommandPoolCreateInfo cmd_pool_info = {
        VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        NULL,
        VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        0 /* FIXME hardcoded queue family index */
    };

    YAGL_LOG_FUNC_SET(yagl_vk_driver_init);

#define X(func) \
    YAGL_VK_GET_SYM(driver, func, vk ## func, EXPORTED);
    YAGL_VK_EXPORTED_FUNCS
#undef X

#define X(func) \
    YAGL_VK_GET_SYM(driver, func, vk ## func, GLOBAL);
    YAGL_VK_GLOBAL_FUNCS
#undef X

    /*
     * Create VkInstance before searching instance level symbols.
     */
    YAGL_VK_CHECK(CreateInstance(&instance_info, NULL, &driver->instance));

#define X(func) \
    YAGL_VK_GET_SYM(driver, func, vk ## func, INSTANCE);
    YAGL_VK_INSTANCE_FUNCS
#undef X

    YAGL_VK_CHECK(EnumeratePhysicalDevices(driver->instance,
                                           &num_pdevs,
                                           NULL));

    pdevs = g_malloc0(num_pdevs * sizeof(*pdevs));

    YAGL_VK_CHECK(EnumeratePhysicalDevices(driver->instance,
                                           &num_pdevs,
                                           pdevs));

    YAGL_LOG_INFO("Found %d physical device%s:",
                  num_pdevs,
                  num_pdevs  == 1 ? "" : "s");

    for (i = 0; i < num_pdevs; ++i) {
        VkPhysicalDeviceProperties pdev_props;
        VkPhysicalDeviceFeatures pdev_features;
        VkPhysicalDeviceMemoryProperties mem_props;

        driver->GetPhysicalDeviceProperties(pdevs[i], &pdev_props);
        driver->GetPhysicalDeviceFeatures(pdevs[i], &pdev_features);

        YAGL_LOG_INFO("[%04x:%04x] %s: api(%u.%u.%u), driver(%u.%u.%u)",
                      pdev_props.vendorID,
                      pdev_props.deviceID,
                      pdev_props.deviceName,
                      VK_VERSION_MAJOR(pdev_props.apiVersion),
                      VK_VERSION_MINOR(pdev_props.apiVersion),
                      VK_VERSION_PATCH(pdev_props.apiVersion),
                      VK_VERSION_MAJOR(pdev_props.driverVersion),
                      VK_VERSION_MINOR(pdev_props.driverVersion),
                      VK_VERSION_PATCH(pdev_props.driverVersion));

        driver->GetPhysicalDeviceQueueFamilyProperties(pdevs[i],
                                                       &num_families,
                                                       NULL);

        families = g_malloc0(num_families * sizeof(*families));

        driver->GetPhysicalDeviceQueueFamilyProperties(pdevs[i],
                                                       &num_families,
                                                       families);

        for (j = 0; j < num_families; ++j) {
            uint32_t bits = families[j].queueFlags;

            YAGL_LOG_INFO("queueFamily/%u %c%c%c%c %u %u",
                          j,
                          bits & VK_QUEUE_GRAPHICS_BIT ? 'G' : '-',
                          bits & VK_QUEUE_COMPUTE_BIT ? 'C' : '-',
                          bits & VK_QUEUE_TRANSFER_BIT ? 'T' : '-',
                          bits & VK_QUEUE_SPARSE_BINDING_BIT ? 'S' : '-',
                          families[j].queueCount,
                          families[j].timestampValidBits);
        }

        g_free(families);
        families = NULL;

        driver->GetPhysicalDeviceMemoryProperties(pdevs[i], &mem_props);

        for (j = 0; j < mem_props.memoryTypeCount; j++) {
            uint32_t bits = mem_props.memoryTypes[j].propertyFlags;

            YAGL_LOG_INFO("memoryType/%u %c%c%c%c%c %u",
                          j,
                          bits & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT ? 'L' : '-',
                          bits & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT ? 'V' : '-',
                          bits & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT ? 'C' : '-',
                          bits & VK_MEMORY_PROPERTY_HOST_CACHED_BIT ? 'C' : '-',
                          bits & VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT ? 'L' : '-',
                          mem_props.memoryTypes[j].heapIndex);
        }

        for (j = 0; j < mem_props.memoryHeapCount; j++) {
            YAGL_LOG_INFO("memoryHeap/%u %u", j, mem_props.memoryHeaps[i].size);
        }

        /*
         * TODO need to check device/queue caps and choose the best suitable
         * ones.
         */

        driver->pdev = pdevs[i];
        driver->pdev_props = pdev_props;
        driver->pdev_features = pdev_features;
        driver->pdev_mem_props = mem_props;

        /*
         * Create default VkDevice with all the available features enabled.
         */
        device_info.pEnabledFeatures = &driver->pdev_features;

        break;
    }

    g_free(pdevs);
    pdevs = NULL;

    /*
     * Create VkDevice before searching for device level symbols.
     */
    YAGL_VK_CHECK(CreateDevice(driver->pdev,
                               &device_info,
                               NULL,
                               &driver->device));

#define X(func) \
    YAGL_VK_GET_SYM(driver, func, vk ## func, DEVICE);
    YAGL_VK_DEVICE_FUNCS
#undef X

    /*
     * FIXME hardcoded indexes.
     */
    driver->GetDeviceQueue(driver->device, 0, 0, &driver->queue);

    YAGL_VK_CHECK(CreateCommandPool(driver->device,
                                    &cmd_pool_info,
                                    NULL,
                                    &driver->cmd_pool));

    return true;

fail:
    driver->queue = VK_NULL_HANDLE;

    if (driver->device != VK_NULL_HANDLE) {
        driver->DestroyDevice(driver->device, NULL);
        driver->device = VK_NULL_HANDLE;
    }

    if (driver->instance != VK_NULL_HANDLE) {
        driver->DestroyInstance(driver->instance, NULL);
        driver->instance = VK_NULL_HANDLE;
    }

    g_free(pdevs);
    g_free(families);

    return false;
}

static void yagl_vk_driver_cleanup(struct yagl_vk_driver *driver)
{
    if (driver->queue != VK_NULL_HANDLE) {
        driver->QueueWaitIdle(driver->queue);
        driver->queue = VK_NULL_HANDLE;
    }

    if (driver->cmd_pool != VK_NULL_HANDLE) {
        driver->DestroyCommandPool(driver->device, driver->cmd_pool, NULL);
        driver->cmd_pool = VK_NULL_HANDLE;
    }

    if (driver->device != VK_NULL_HANDLE) {
        driver->DeviceWaitIdle(driver->device);
        driver->DestroyDevice(driver->device, NULL);
        driver->device = VK_NULL_HANDLE;
    }

    if (driver->instance != VK_NULL_HANDLE) {
        driver->DestroyInstance(driver->instance, NULL);
        driver->instance = VK_NULL_HANDLE;
    }

    if (driver->dyn_lib) {
        yagl_dyn_lib_destroy(driver->dyn_lib);
    }
}

static void yagl_vk_driver_destroy(struct yagl_vk_driver *driver)
{
    yagl_vk_driver_cleanup(driver);

    g_free(driver);
}

struct yagl_vk_driver *yagl_vk_driver_create(const char *vk_loader,
                                             struct winsys_interface *wsi)
{
    struct yagl_vk_driver *driver = NULL;

    YAGL_LOG_FUNC_SET(yagl_vk_driver_create);

    vk_loader = vk_loader ? : LIBVK_IMAGE_NAME;

    if (!vk_loader) {
        YAGL_LOG_ERROR("No Vulkan loader specified");
        goto fail;
    }

    driver = g_malloc0(sizeof(*driver));

    if (!driver) {
        goto fail;
    }

    driver->dyn_lib = yagl_dyn_lib_create();

    if (!driver->dyn_lib) {
        goto fail;
    }

    if (!yagl_dyn_lib_load(driver->dyn_lib, vk_loader)) {
        YAGL_LOG_ERROR("Unable to load %s: %s",
                       vk_loader,
                       yagl_dyn_lib_get_error(driver->dyn_lib));
        goto fail;
    }

    if (!yagl_vk_driver_init(driver)) {
        YAGL_LOG_ERROR("Init failed");
        goto fail;
    }

    driver->wsi = wsi;
    driver->destroy = yagl_vk_driver_destroy;

    return driver;

fail:
    if (driver) {
        yagl_vk_driver_cleanup(driver);
    }

    g_free(driver);

    return NULL;
}
