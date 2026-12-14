/**
 * @file pal_graphics.h
 *
 * Copyright (C) 2025-2026 Nicholas Agbo <agbonicholas04@gmail.com>
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source distribution.
 */

/**
 * @defgroup pal_graphics Graphics
 * @brief Adapters, devices, queues, swapchains, resources, pipelines and supports custom backends.
 * @ingroup pal_graphics
 */

#ifndef PAL_GRAPHICS_H
#define PAL_GRAPHICS_H

#include "graphics/acceleration_structure.h"
#include "graphics/adapter.h"
#include "graphics/buffer.h"
#include "graphics/cmdbuffer.h"
#include "graphics/cmd.h"
#include "graphics/descriptor.h"
#include "graphics/device.h"
#include "graphics/format.h"
#include "graphics/image.h"
#include "graphics/init.h"
#include "graphics/memory.h"
#include "graphics/pipeline.h"
#include "graphics/queue.h"
#include "graphics/sampler.h"
#include "graphics/sbt.h"
#include "graphics/swapchain.h"
#include "graphics/sync.h"
#include "graphics/vtable1.h"
#include "graphics/vtable2.h"
#include "graphics/vtable3.h"
#include "graphics/vuid.h"

#endif // PAL_GRAPHICS_H