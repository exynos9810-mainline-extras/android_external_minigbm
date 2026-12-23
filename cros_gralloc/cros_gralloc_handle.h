/*
 * Copyright 2016 The Chromium OS Authors. All rights reserved.
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

#ifndef CROS_GRALLOC_HANDLE_H
#define CROS_GRALLOC_HANDLE_H

#include <cstdint>
#include <cutils/native_handle.h>

#define DRV_MAX_PLANES 4
#define DRV_MAX_FDS (DRV_MAX_PLANES + 1)

#ifdef CROS_GRALLOC_SAMSUNG_HANDLE
/*
 * Samsung's camera HAL is built against the private_handle_t of Samsung's gralloc 3 and reads the
 * fields below straight out of the buffer handle. The file descriptors are where it expects them;
 * this block puts the rest at the same offsets (0x20 up to 0x94 of the handle). It also takes a
 * handle for one of its own only with this magic number and the size of that struct, 65 ints and
 * descriptors after the native_handle_t.
 */
#define CROS_GRALLOC_SAMSUNG_MAGIC 0x03141592
/*
 * A bit of private_handle_t::flags that Samsung's gralloc does not use. It tells a buffer of this
 * allocator apart from the look-alike handles the camera stack makes up for its own buffers.
 */
#define CROS_GRALLOC_SAMSUNG_FLAG_PLATFORM (1u << 31)
struct cros_gralloc_samsung_fields {
	uint32_t magic;
	uint32_t flags;
	int32_t width;
	int32_t height;
	int32_t req_format;
	uint32_t padding;
	uint64_t producer_usage;
	uint64_t consumer_usage;
	uint64_t internal_format;
	uint64_t alloc_format;
	struct {
		uint32_t offset;
		uint32_t byte_stride;
		uint32_t alloc_width;
		uint32_t alloc_height;
	} plane_info[3];
	int32_t sizes[3]; /* size of the memory behind each file descriptor */
} __attribute__((packed));
#endif

struct cros_gralloc_handle : public native_handle_t {
	/*
	 * File descriptors must immediately follow the native_handle_t base and used file
	 * descriptors must be packed at the beginning of this array to work with
	 * native_handle_clone().
	 *
	 * This field contains 'num_planes' plane file descriptors followed by an optional metadata
	 * reserved region file descriptor if 'reserved_region_size' is greater than zero.
	 */
	int32_t fds[DRV_MAX_FDS];
#ifdef CROS_GRALLOC_SAMSUNG_HANDLE
	struct cros_gralloc_samsung_fields samsung;
#endif
	uint32_t strides[DRV_MAX_PLANES];
	uint32_t offsets[DRV_MAX_PLANES];
	uint32_t sizes[DRV_MAX_PLANES];
	uint32_t id;
	uint32_t width;
	uint32_t height;
	uint32_t format; /* DRM format */
	uint32_t tiling;
	uint64_t format_modifier;
	uint64_t use_flags; /* Buffer creation flags */
	uint32_t magic;
	uint32_t pixel_stride;
	int32_t droid_format;
	int64_t usage; /* Android usage. */
	uint32_t num_planes;
	uint64_t reserved_region_size;
	uint64_t total_size; /* Total allocation size */
} __attribute__((packed));

typedef const struct cros_gralloc_handle *cros_gralloc_handle_t;

#endif
