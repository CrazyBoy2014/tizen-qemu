#ifndef _QEMU_WINSYS_H
#define _QEMU_WINSYS_H

#include "qemu/osdep.h"
#include "qemu-common.h"
#include "hw/qdev-core.h"

typedef uint32_t winsys_id;

struct winsys_surface
{
    uint32_t width;
    uint32_t height;

    void (*acquire)(struct winsys_surface */*sfc*/);
    void (*release)(struct winsys_surface */*sfc*/);

    void (*set_dirty)(struct winsys_surface */*sfc*/);

    void (*draw_pixels)(struct winsys_surface */*sfc*/, uint8_t */*pixels*/);

    void (*draw_pixels_scaled)(struct winsys_surface */*sfc*/,
                               uint8_t */*pixels*/,
                               uint32_t /*width*/,
                               uint32_t /*height*/);

    void (*draw_vulkan_image)(struct winsys_surface */*sfc*/,
                              uint64_t /*image*/);
};

struct winsys_info
{
};

struct winsys_interface
{
    struct winsys_info *ws_info;

    /*
     * Acquires surface corresponding to winsys id. NULL if no such surface.
     */
    struct winsys_surface *(*acquire_surface)(struct winsys_interface */*wsi*/,
                                              winsys_id /*id*/);

    void (*fence_ack)(struct winsys_interface */*wsi*/,
                      uint32_t /*fence_seq*/);
};

#define TYPE_WSIOBJECT "wsi"

typedef struct {
    Object base;
    struct winsys_interface *wsi;
    struct winsys_interface *gl_wsi;
} WSIObject;

#define WSIOBJECT(obj) \
   OBJECT_CHECK(WSIObject, obj, TYPE_WSIOBJECT)

WSIObject *wsiobject_find(const char *id);

#endif
