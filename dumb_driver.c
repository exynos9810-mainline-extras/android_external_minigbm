/*
 * Copyright 2020 The Chromium OS Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

#include <errno.h>

#include "drv_helpers.h"
#include "drv_priv.h"
#include "util.h"

#define INIT_DUMB_DRIVER_WITH_NAME(driver, _name)                                                  \
	const struct backend backend_##driver = {                                                  \
		.name = _name,                                                                     \
		.init = dumb_driver_init,                                                          \
		.bo_create = drv_dumb_bo_create,                                                   \
		.bo_create_with_modifiers = dumb_bo_create_with_modifiers,                         \
		.bo_destroy = drv_dumb_bo_destroy,                                                 \
		.bo_import = drv_prime_bo_import,                                                  \
		.bo_export = drv_prime_bo_export,                                                  \
		.bo_map = drv_dumb_bo_map,                                                         \
		.bo_unmap = drv_bo_munmap,                                                         \
		.resolve_format_and_use_flags = dumb_resolve_format_and_use_flags,           \
	};

#define INIT_DUMB_DRIVER(driver) INIT_DUMB_DRIVER_WITH_NAME(driver, #driver)

static const uint32_t scanout_render_formats[] = { DRM_FORMAT_ARGB8888, DRM_FORMAT_XRGB8888,
						   DRM_FORMAT_ABGR8888, DRM_FORMAT_XBGR8888,
						   DRM_FORMAT_BGR888,	DRM_FORMAT_RGB565 };

static const uint32_t texture_only_formats[] = { DRM_FORMAT_R8, DRM_FORMAT_NV12, DRM_FORMAT_NV21,
						 DRM_FORMAT_YVU420, DRM_FORMAT_YVU420_ANDROID };

static void dumb_resolve_format_and_use_flags(struct driver *drv, uint32_t format,
					      uint64_t use_flags, uint32_t *out_format,
					      uint64_t *out_use_flags)
{
	drv_resolve_format_and_use_flags_helper(drv, format, use_flags, out_format, out_use_flags);

#ifdef CROS_GRALLOC_SAMSUNG_HANDLE
	/* Samsung's camera HAL writes NV21 into flexible YUV buffers, as its gralloc allocates */
	if ((use_flags & BO_USE_CAMERA_WRITE) &&
	    (format == DRM_FORMAT_FLEX_YCbCr_420_888 ||
	     format == DRM_FORMAT_FLEX_IMPLEMENTATION_DEFINED))
		*out_format = DRM_FORMAT_NV21;
#endif

	/*
	 * No plane scans NV12 out here. Composer overlay usage, which video
	 * decoders add to their buffers, is only a hint.
	 */
	if (*out_format == DRM_FORMAT_NV12 || *out_format == DRM_FORMAT_NV21)
		*out_use_flags &= ~BO_USE_SCANOUT;
}

static int dumb_driver_init(struct driver *drv)
{
	drv_add_combinations(drv, scanout_render_formats, ARRAY_SIZE(scanout_render_formats),
			     &LINEAR_METADATA, BO_USE_RENDER_MASK | BO_USE_SCANOUT);

	drv_add_combinations(drv, texture_only_formats, ARRAY_SIZE(texture_only_formats),
			     &LINEAR_METADATA, BO_USE_TEXTURE_MASK);

	drv_modify_combination(drv, DRM_FORMAT_R8, &LINEAR_METADATA,
			       BO_USE_HW_VIDEO_ENCODER | BO_USE_HW_VIDEO_DECODER |
				   BO_USE_CAMERA_READ | BO_USE_CAMERA_WRITE |
				   BO_USE_GPU_DATA_BUFFER | BO_USE_SENSOR_DIRECT_DATA);
	drv_modify_combination(drv, DRM_FORMAT_NV12, &LINEAR_METADATA,
			       BO_USE_HW_VIDEO_ENCODER | BO_USE_HW_VIDEO_DECODER |
				   BO_USE_CAMERA_READ | BO_USE_CAMERA_WRITE);
	drv_modify_combination(drv, DRM_FORMAT_NV21, &LINEAR_METADATA,
			       BO_USE_HW_VIDEO_ENCODER
#ifdef CROS_GRALLOC_SAMSUNG_HANDLE
				   | BO_USE_CAMERA_READ | BO_USE_CAMERA_WRITE
#endif
	);

	return drv_modify_linear_combinations(drv);
}

static int dumb_bo_create_with_modifiers(struct bo *bo, uint32_t width, uint32_t height,
					 uint32_t format, const uint64_t *modifiers, uint32_t count)
{
	for (uint32_t i = 0; i < count; i++) {
		if (modifiers[i] == DRM_FORMAT_MOD_LINEAR) {
			return drv_dumb_bo_create(bo, width, height, format, 0);
		}
	}

	return -EINVAL;
}

INIT_DUMB_DRIVER(evdi)
INIT_DUMB_DRIVER(exynos9810)
INIT_DUMB_DRIVER(komeda)
INIT_DUMB_DRIVER(marvell)
INIT_DUMB_DRIVER(meson)
INIT_DUMB_DRIVER(nouveau)
INIT_DUMB_DRIVER(radeon)
INIT_DUMB_DRIVER_WITH_NAME(sun4i_drm, "sun4i-drm")
INIT_DUMB_DRIVER(synaptics)
INIT_DUMB_DRIVER(udl)
INIT_DUMB_DRIVER(vkms)
/* Exynos 9810 bring-up: scanout is the bootloader framebuffer exposed by simpledrm */
INIT_DUMB_DRIVER(simpledrm)

#ifndef DRV_ROCKCHIP
INIT_DUMB_DRIVER(rockchip)
#endif
#ifndef DRV_MEDIATEK
INIT_DUMB_DRIVER(mediatek)
#endif
