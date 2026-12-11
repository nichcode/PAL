/**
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
 * 2. Altered source versions must be plainly marked as such, and must not
 *    misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source distribution.
 */

#include "d3d12_helper.h"
#include "pal2/graphics/image.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL createImageD3D12(
    PalDevice* device,
    const PalImageCreateInfo* info,
    PalImage** image)
{
    HRESULT result = S_OK;
    ImageD3D12* imageDx = nullptr;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;

    imageDx = palAllocate(g_D3D12.allocator, sizeof(ImageD3D12), 0);
    if (!imageDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    memset(imageDx, 0, sizeof(ImageD3D12));
    imageDx->desc.Width = (UINT64)info->width;
    imageDx->desc.Height = (UINT)info->height;
    imageDx->desc.DepthOrArraySize = (UINT16)info->arrayLayerCount;
    imageDx->desc.MipLevels = (UINT16)info->mipLevelCount;
    imageDx->desc.Format = formatToD3D12(info->format);
    imageDx->desc.SampleDesc.Count = samplesToD3D12(info->sampleCount);
    imageDx->desc.SampleDesc.Quality = 0;

    imageDx->desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    if (info->type == PAL_IMAGE_TYPE_3D) {
        imageDx->desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE3D;
        imageDx->desc.DepthOrArraySize = (UINT16)info->depth;

    } else if (info->type == PAL_IMAGE_TYPE_1D) {
        imageDx->desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE1D;
    }

    if (info->usages & PAL_IMAGE_USAGE_COLOR_ATTACHEMENT) {
        imageDx->desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
    }

    if (info->usages & PAL_IMAGE_USAGE_DEPTH_ATTACHEMENT) {
        imageDx->desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
    }

    if (info->usages & PAL_IMAGE_USAGE_STORAGE) {
        imageDx->desc.Flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    }

    imageDx->isMemoryManaged = PAL_FALSE;
    if (info->memoryUsage != PAL_IMAGE_MEMORY_USAGE_MANUAL) {
        D3D12_HEAP_PROPERTIES heapProps = {0};
        heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;

        result = deviceDx->handle->lpVtbl->CreateCommittedResource(
            deviceDx->handle,
            &heapProps,
            0,
            &imageDx->desc,
            D3D12_RESOURCE_STATE_COMMON,
            nullptr,
            &g_IID_Resource,
            (void**)&imageDx->handle);

        if (FAILED(result)) {
            palFree(g_D3D12.allocator, imageDx);
            return makeResultD3D12(result);
        }

        pollMessagesD3D12(deviceDx);
        imageDx->isMemoryManaged = PAL_TRUE;
    }

    imageDx->info.depth = info->depth;
    imageDx->info.arrayLayerCount = info->arrayLayerCount;
    imageDx->info.belongsToSwapchain = PAL_FALSE;
    imageDx->info.type = info->type;
    imageDx->info.format = info->format;
    imageDx->info.usages = info->usages;
    imageDx->info.height = info->height;
    imageDx->info.mipLevelCount = info->mipLevelCount;
    imageDx->info.sampleCount = info->sampleCount;
    imageDx->info.width = info->width;

    imageDx->device = deviceDx;
    *image = (PalImage*)imageDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyImageD3D12(PalImage* image)
{
    ImageD3D12* imageDx = (ImageD3D12*)image;
    if (imageDx->handle && !imageDx->info.belongsToSwapchain) {
        imageDx->handle->lpVtbl->Release(imageDx->handle);
    }
    palFree(g_D3D12.allocator, imageDx);
}

void PAL_CALL getImageInfoD3D12(
    PalImage* image,
    PalImageInfo* info)
{
    ImageD3D12* imageDx = (ImageD3D12*)image;
    *info = imageDx->info;
}

void PAL_CALL getImageMemoryRequirementsD3D12(
    PalImage* image,
    PalMemoryRequirements* requirements)
{
    ImageD3D12* imageDx = (ImageD3D12*)image;
    ID3D12Device5* device = imageDx->device->handle;

    D3D12_RESOURCE_ALLOCATION_INFO allocationInfo = {0};
    D3D12_RESOURCE_ALLOCATION_INFO __ret = {0};
    allocationInfo = *device->lpVtbl->GetResourceAllocationInfo(device, &__ret, 0, 1, &imageDx->desc);

    requirements->supportedMemoryTypes = (1u << PAL_MEMORY_TYPE_GPU_ONLY);
    if (imageDx->desc.Flags & (D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL)) {
        requirements->memoryMask = PAL_D3D12_HEAP_MASK_ALLOW_ONLY_RT_DS_TEXTURES;
    } else {
        requirements->memoryMask = PAL_D3D12_HEAP_MASK_ALLOW_ONLY_NON_RT_DS_TEXTURES;
    }

    if (imageDx->desc.SampleDesc.Count > 1) {
        requirements->memoryMask |= PAL_D3D12_HEAP_MASK_MSAA_ALIGNMENT;
    }

    requirements->alignment = allocationInfo.Alignment;
    requirements->size = allocationInfo.SizeInBytes;
}

PalResult PAL_CALL bindImageMemoryD3D12(
    PalImage* image,
    PalMemory* memory,
    uint64_t offset)
{
    HRESULT result = S_OK;
    ImageD3D12* imageDx = (ImageD3D12*)image;
    MemoryD3D12* memoryImpl = (MemoryD3D12*)memory;
    ID3D12Device5* device = imageDx->device->handle;

    if (imageDx->info.belongsToSwapchain) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_D3D12, 0);
    }

    if (imageDx->isMemoryManaged) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_D3D12, 0);
    }

    result = device->lpVtbl->CreatePlacedResource(
        device,
        memoryImpl->handle,
        offset,
        &imageDx->desc,
        D3D12_RESOURCE_STATE_COMMON,
        nullptr,
        &g_IID_Resource,
        (void**)&imageDx->handle);

    if (FAILED(result)) {
        return makeResultD3D12(result);
    }

    pollMessagesD3D12(imageDx->device);
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL computeImageStagingRequirementsD3D12(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    PalImageStagingRequirements* requirements)
{
    (void)device;

    uint32_t imageFormatSize = getFormatSizeD3D12(imageFormat);
    uint32_t rowPitch = copyInfo->bufferRowLength
                            ? copyInfo->bufferRowLength
                            : (uint32_t)alignUp((uint64_t)copyInfo->imageWidth * imageFormatSize, TEXTURE_PITCH);

    uint32_t bufferImageHeight = copyInfo->bufferImageHeight ? copyInfo->bufferImageHeight : copyInfo->imageHeight;
    uint32_t layerCount = copyInfo->ImageArrayLayerCount ? copyInfo->ImageArrayLayerCount : 1;
    uint32_t sliceCount = layerCount * copyInfo->imageDepth;

    requirements->bufferRowLength = rowPitch;
    requirements->bufferImageHeight = bufferImageHeight;
    requirements->bufferSize = (uint64_t)rowPitch * bufferImageHeight * sliceCount;
}

void PAL_CALL writeImageStagingD3D12(
    PalDevice* device,
    PalFormat imageFormat,
    const PalBufferImageCopyInfo* copyInfo,
    const void* srcData,
    void* ptr)
{
    (void)device;

    uint32_t imageFormatSize = getFormatSizeD3D12(imageFormat);
    uint32_t srcRowPitch = copyInfo->imageWidth * imageFormatSize;
    uint32_t dstRowPitch = copyInfo->bufferRowLength
                               ? copyInfo->bufferRowLength
                               : (uint32_t)alignUp((uint64_t)copyInfo->imageWidth * imageFormatSize, TEXTURE_PITCH);

    uint32_t dstImageHeight = copyInfo->bufferImageHeight ? copyInfo->bufferImageHeight : copyInfo->imageHeight;

    const size_t dstSlicePitch = (size_t)dstRowPitch * dstImageHeight;
    const size_t srcSlicePitch = (size_t)srcRowPitch * copyInfo->imageHeight;
    uint32_t layerCount = copyInfo->ImageArrayLayerCount ? copyInfo->ImageArrayLayerCount : 1;
    uint32_t sliceCount = layerCount * copyInfo->imageDepth;

    uint8_t* dst = (uint8_t*)ptr + copyInfo->bufferOffset;
    const uint8_t* src = (const uint8_t*)srcData;

    for (uint32_t z = 0; z < sliceCount; z++) {
        for (uint32_t y = 0; y < copyInfo->imageHeight; y++) {
            memcpy(
                dst + (size_t)z * dstSlicePitch + (size_t)y * dstRowPitch,
                src + (size_t)z * srcSlicePitch + (size_t)y * srcRowPitch,
                srcRowPitch);
        }
    }
}

PalResult PAL_CALL createImageViewD3D12(
    PalDevice* device,
    PalImage* image,
    const PalImageViewCreateInfo* info,
    PalImageView** imageView)
{
    ImageViewD3D12* imageViewDx = nullptr;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    ImageD3D12* imageDx = (ImageD3D12*)image;

    imageViewDx = palAllocate(g_D3D12.allocator, sizeof(ImageViewD3D12), 0);
    if (!imageViewDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    memset(imageViewDx, 0, sizeof(ImageViewD3D12));
    imageViewDx->heapIndex = UINT32_MAX;
    PalBool hasRTV = (imageDx->desc.Flags & D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET) != 0;
    PalBool hasDSV = (imageDx->desc.Flags & D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) != 0;

    imageViewDx->format = formatToD3D12(info->format);
    if (info->subresourceRange.aspect == PAL_IMAGE_ASPECT_COLOR && hasRTV) {
        RTVHeapAllocator* allocator = &deviceDx->rtvAllocator;
        uint32_t index = allocator->freeTop;
        if (index >= MAX_RTV) {
            palFree(g_D3D12.allocator, imageViewDx);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
        }
        allocator->freeTop = allocator->freeList[index];

        D3D12_CPU_DESCRIPTOR_HANDLE dst;
        dst.ptr = getDescriptorHandleD3D12(index, allocator->incrementSize, allocator->baseOffset);

        D3D12_RENDER_TARGET_VIEW_DESC desc = {0};
        desc.Format = imageViewDx->format;
        fillSubresourceD3D12(DESC_TYPE_RTV, info->type, &info->subresourceRange, &desc);
        imageViewDx->heapIndex = index;
        deviceDx->handle->lpVtbl->CreateRenderTargetView(deviceDx->handle, imageDx->handle, &desc, dst);

    } else if (info->subresourceRange.aspect != PAL_IMAGE_ASPECT_COLOR && hasDSV) {
        DSVHeapAllocator* allocator = &deviceDx->dsvAllocator;
        uint32_t index = allocator->freeTop;
        if (index >= MAX_DSV) {
            palFree(g_D3D12.allocator, imageViewDx);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
        }
        allocator->freeTop = allocator->freeList[index];

        D3D12_CPU_DESCRIPTOR_HANDLE dst;
        dst.ptr = getDescriptorHandleD3D12(index, allocator->incrementSize, allocator->baseOffset);

        D3D12_DEPTH_STENCIL_VIEW_DESC desc = {0};
        desc.Format = imageViewDx->format;
        fillSubresourceD3D12(DESC_TYPE_DSV, info->type, &info->subresourceRange, &desc);
        imageViewDx->heapIndex = index;
        deviceDx->handle->lpVtbl->CreateDepthStencilView(deviceDx->handle, imageDx->handle, &desc, dst);
    }

    imageViewDx->range = info->subresourceRange;
    imageViewDx->type = info->type;
    imageViewDx->image = imageDx;

    imageViewDx->device = deviceDx;
    *imageView = (PalImageView*)imageViewDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyImageViewD3D12(PalImageView* imageView)
{
    ImageViewD3D12* imageViewImpl = (ImageViewD3D12*)imageView;
    DeviceD3D12* device = imageViewImpl->device;

    if (imageViewImpl->heapIndex != UINT32_MAX) {
        if (imageViewImpl->range.aspect == PAL_IMAGE_ASPECT_COLOR) {
            RTVHeapAllocator* allocator = &device->rtvAllocator;
            allocator->freeList[imageViewImpl->heapIndex] = allocator->freeTop;
            allocator->freeTop = imageViewImpl->heapIndex;
        } else {
            DSVHeapAllocator* allocator = &device->dsvAllocator;
            allocator->freeList[imageViewImpl->heapIndex] = allocator->freeTop;
            allocator->freeTop = imageViewImpl->heapIndex;
        }
    }

    palFree(g_D3D12.allocator, imageViewImpl);
}

#endif // PAL_HAS_D3D12_BACKEND