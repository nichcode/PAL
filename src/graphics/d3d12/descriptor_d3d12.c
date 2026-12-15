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
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source distribution.
 */

#include "d3d12_helper.h"
#include "pal2/graphics/descriptor.h"

#if PAL_HAS_D3D12_BACKEND

PalResult PAL_CALL createDescriptorSetLayoutD3D12(
    PalDevice* device,
    const PalDescriptorSetLayoutCreateInfo* info,
    PalDescriptorSetLayout** layout)
{
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    DescriptorSetLayoutD3D12* layoutDx = nullptr;
    DescriptorSetBinding* bindings = nullptr;
    uint32_t count = info->bindingCount;

    if (info->flags != 0 && !(deviceDx->features & PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    layoutDx = palAllocate(g_D3D12.allocator, sizeof(DescriptorSetLayoutD3D12), 0);
    if (!layoutDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(layoutDx, 0, sizeof(DescriptorSetLayoutD3D12));

    if (count > 0) {
        bindings = palAllocate(g_D3D12.allocator, sizeof(DescriptorSetBinding) * count, 0);
        if (!bindings) {
            palFree(g_D3D12.allocator, layoutDx);
            return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
        }
        memset(bindings, 0, sizeof(DescriptorSetBinding) * count);
    }

    D3D12_DESCRIPTOR_RANGE_FLAGS rangeFlags = D3D12_DESCRIPTOR_RANGE_FLAG_NONE;
    if (info->flags & PAL_DESCRIPTOR_INDEXING_FLAG_UPDATE_AFTER_BIND) {
        rangeFlags = D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE;
    }

    uint32_t resourceOffset = 0;
    uint32_t samplerOffset = 0;
    uint32_t SRVRegister = 0;
    uint32_t UAVRegister = 0;
    uint32_t CBVRegister = 0;

    uint32_t sampledImageCount = 0;
    uint32_t storageImageCount = 0;
    uint32_t storageBufferCount = 0;
    uint32_t uniformBufferCount = 0;
    uint32_t tlasCount = 0;
    uint32_t samplerCount = 0;

    for (uint32_t i = 0; i < count; i++) {
        DescriptorSetBinding* binding = &bindings[i];
        binding->type = info->bindings[i].descriptorType;

        binding->range.NumDescriptors = info->bindings[i].descriptorCount;
        binding->range.Flags = rangeFlags;
        binding->range.RegisterSpace = 0;

        switch (info->bindings[i].descriptorType) {
        case PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE: {
            binding->range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
            binding->range.BaseShaderRegister = SRVRegister;

            binding->range.OffsetInDescriptorsFromTableStart = resourceOffset;
            resourceOffset += info->bindings[i].descriptorCount;
            tlasCount += info->bindings[i].descriptorCount;
            SRVRegister += info->bindings[i].descriptorCount;
            break;
        }

        case PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE: {
            binding->range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
            binding->range.BaseShaderRegister = SRVRegister;

            binding->range.OffsetInDescriptorsFromTableStart = resourceOffset;
            resourceOffset += info->bindings[i].descriptorCount;
            sampledImageCount += info->bindings[i].descriptorCount;
            SRVRegister += info->bindings[i].descriptorCount;
            break;
        }

        case PAL_DESCRIPTOR_TYPE_SAMPLER: {
            binding->range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
            binding->range.BaseShaderRegister = samplerCount;

            binding->range.OffsetInDescriptorsFromTableStart = samplerOffset;
            samplerOffset += info->bindings[i].descriptorCount;
            samplerCount += info->bindings[i].descriptorCount;
            break;
        }

        case PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER: {
            binding->range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
            binding->range.BaseShaderRegister = UAVRegister;

            binding->range.OffsetInDescriptorsFromTableStart = resourceOffset;
            resourceOffset += info->bindings[i].descriptorCount;
            storageBufferCount += info->bindings[i].descriptorCount;
            UAVRegister += info->bindings[i].descriptorCount;
            break;
        }

        case PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE: {
            binding->range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
            binding->range.BaseShaderRegister = UAVRegister;

            binding->range.OffsetInDescriptorsFromTableStart = resourceOffset;
            resourceOffset += info->bindings[i].descriptorCount;
            storageImageCount += info->bindings[i].descriptorCount;
            UAVRegister += info->bindings[i].descriptorCount;
            break;
        }

        case PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER: {
            binding->range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
            binding->range.BaseShaderRegister = CBVRegister;

            binding->range.OffsetInDescriptorsFromTableStart = resourceOffset;
            resourceOffset += info->bindings[i].descriptorCount;
            uniformBufferCount += info->bindings[i].descriptorCount;
            CBVRegister += info->bindings[i].descriptorCount;
            break;
        }
        }
    }

    if (sampledImageCount > deviceDx->limits.maxDescriptorSampledImages ||
        storageImageCount > deviceDx->limits.maxDescriptorStorageImages ||
        storageBufferCount > deviceDx->limits.maxDescriptorStorageBuffers ||
        uniformBufferCount > deviceDx->limits.maxDescriptorUniformBuffers ||
        tlasCount > deviceDx->limits.maxDescriptorAccelerationStructures ||
        samplerCount > deviceDx->limits.maxDescriptorSamplers) {
        if (bindings) {
            palFree(g_D3D12.allocator, bindings);
        }
        palFree(g_D3D12.allocator, layoutDx);
        return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
    }

    layoutDx->flags = info->flags;
    layoutDx->bindingCount = info->bindingCount;
    layoutDx->samplerCount = samplerCount;
    layoutDx->bindings = bindings;
    *layout = (PalDescriptorSetLayout*)layoutDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDescriptorSetLayoutD3D12(PalDescriptorSetLayout* layout)
{
    DescriptorSetLayoutD3D12* layoutDx = (DescriptorSetLayoutD3D12*)layout;
    if (layoutDx->bindings) {
        palFree(g_D3D12.allocator, layoutDx->bindings);
    }
    palFree(g_D3D12.allocator, layoutDx);
}

PalResult PAL_CALL createDescriptorPoolD3D12(
    PalDevice* device,
    const PalDescriptorPoolCreateInfo* info,
    PalDescriptorPool** pool)
{
    HRESULT result = S_OK;
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    DescriptorPoolD3D12* poolDx = nullptr;

    if (info->flags != 0 && !(deviceDx->features & PAL_ADAPTER_FEATURE_DESCRIPTOR_INDEXING)) {
        return palMakeResult(PAL_RESULT_CODE_FEATURE_NOT_SUPPORTED, PAL_RESULT_SOURCE_D3D12, 0);
    }

    poolDx = palAllocate(g_D3D12.allocator, sizeof(DescriptorPoolD3D12), 0);
    if (!poolDx) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    memset(poolDx, 0, sizeof(DescriptorPoolD3D12));
    poolDx->sets = palAllocate(g_D3D12.allocator, sizeof(DescriptorSetD3D12) * info->maxDescriptorSets, 0);
    if (!poolDx->sets) {
        palFree(g_D3D12.allocator, poolDx);
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }
    memset(poolDx->sets, 0, sizeof(DescriptorSetD3D12) * info->maxDescriptorSets);

    uint32_t resourceCount = 0;
    DescriptorHeapLimits* limits = &poolDx->limits;
    for (uint32_t i = 0; i < info->bindingSizeCount; i++) {
        const PalDescriptorPoolBindingSize* bindingSize = &info->bindingSizes[i];
        if (bindingSize->descriptorType == PAL_DESCRIPTOR_TYPE_SAMPLER) {
            limits->maxSamplers += bindingSize->bindingCount;

        } else if (bindingSize->descriptorType == PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER) {
            limits->maxUniformBuffers += bindingSize->bindingCount;
            resourceCount += bindingSize->bindingCount;

        } else if (bindingSize->descriptorType == PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER) {
            limits->maxStorageBuffers += bindingSize->bindingCount;
            resourceCount += bindingSize->bindingCount;

        } else if (bindingSize->descriptorType == PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE) {
            limits->maxSampledImages += bindingSize->bindingCount;
            resourceCount += bindingSize->bindingCount;

        } else if (bindingSize->descriptorType == PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE) {
            limits->maxStorageImages += bindingSize->bindingCount;
            resourceCount += bindingSize->bindingCount;

        } else if (bindingSize->descriptorType == PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE) {
            limits->maxAs += bindingSize->bindingCount;
            resourceCount += bindingSize->bindingCount;
        }
    }

    if (resourceCount) {
        DescriptorHeap* heap = &poolDx->resourceHeap;
        D3D12_CPU_DESCRIPTOR_HANDLE __ret, handle;
        D3D12_GPU_DESCRIPTOR_HANDLE __gpuRet, gpuHandle;

        D3D12_DESCRIPTOR_HEAP_DESC desc = {0};
        desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        desc.NumDescriptors = resourceCount;

        result = deviceDx->handle->lpVtbl->CreateDescriptorHeap(
            deviceDx->handle,
            &desc,
            &g_IID_DescriptorHeap,
            (void**)&heap->handle);

        if (FAILED(result)) {
            palFree(g_D3D12.allocator, poolDx->sets);
            palFree(g_D3D12.allocator, poolDx);
            return makeResultD3D12(result);
        }
        pollMessagesD3D12(deviceDx);

        heap->incrementSize = deviceDx->handle->lpVtbl->GetDescriptorHandleIncrementSize(
            deviceDx->handle,
            D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        handle = *heap->handle->lpVtbl->GetCPUDescriptorHandleForHeapStart(heap->handle, &__ret);
        heap->cpuBase = handle.ptr;

        gpuHandle = *heap->handle->lpVtbl->GetGPUDescriptorHandleForHeapStart(heap->handle, &__gpuRet);
        heap->gpuBase = gpuHandle.ptr;

        poolDx->hasResourceHeap = PAL_TRUE;
    }

    if (limits->maxSamplers) {
        DescriptorHeap* heap = &poolDx->samplerHeap;
        D3D12_CPU_DESCRIPTOR_HANDLE __ret, handle;
        D3D12_GPU_DESCRIPTOR_HANDLE __gpuRet, gpuHandle;

        D3D12_DESCRIPTOR_HEAP_DESC desc = {0};
        desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
        desc.NumDescriptors = limits->maxSamplers;

        result = deviceDx->handle->lpVtbl->CreateDescriptorHeap(
            deviceDx->handle,
            &desc,
            &g_IID_DescriptorHeap,
            (void**)&heap->handle);

        if (FAILED(result)) {
            if (poolDx->hasResourceHeap) {
                poolDx->resourceHeap.handle->lpVtbl->Release(poolDx->resourceHeap.handle);
            }
            palFree(g_D3D12.allocator, poolDx->sets);
            palFree(g_D3D12.allocator, poolDx);
            return makeResultD3D12(result);
        }
        pollMessagesD3D12(deviceDx);

        heap->incrementSize = deviceDx->handle->lpVtbl->GetDescriptorHandleIncrementSize(
            deviceDx->handle,
            D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);

        handle = *heap->handle->lpVtbl->GetCPUDescriptorHandleForHeapStart(heap->handle, &__ret);
        heap->cpuBase = handle.ptr;

        gpuHandle = *heap->handle->lpVtbl->GetGPUDescriptorHandleForHeapStart(heap->handle, &__gpuRet);
        heap->gpuBase = gpuHandle.ptr;

        poolDx->hasSamplerHeap = PAL_TRUE;
    }

    poolDx->flags = info->flags;
    poolDx->maxSets = info->maxDescriptorSets;
    *pool = (PalDescriptorPool*)poolDx;
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL destroyDescriptorPoolD3D12(PalDescriptorPool* pool)
{
    DescriptorPoolD3D12* poolDx = (DescriptorPoolD3D12*)pool;
    if (poolDx->hasResourceHeap) {
        poolDx->resourceHeap.handle->lpVtbl->Release(poolDx->resourceHeap.handle);
    }

    if (poolDx->hasSamplerHeap) {
        poolDx->samplerHeap.handle->lpVtbl->Release(poolDx->samplerHeap.handle);
    }

    palFree(g_D3D12.allocator, poolDx->sets);
    palFree(g_D3D12.allocator, poolDx);
}

PalResult PAL_CALL resetDescriptorPoolD3D12(PalDescriptorPool* pool)
{
    DescriptorPoolD3D12* poolDx = (DescriptorPoolD3D12*)pool;
    poolDx->resourceHeap.nextOffset = 0;
    poolDx->samplerHeap.nextOffset = 0;
    poolDx->usedSets = 0;

    poolDx->limits.usedAs = 0;
    poolDx->limits.usedSampledImages = 0;
    poolDx->limits.usedSamplers = 0;
    poolDx->limits.usedStorageBuffers = 0;
    poolDx->limits.usedStorageImages = 0;
    poolDx->limits.usedUniformBuffers = 0;

    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL allocateDescriptorSetD3D12(
    PalDevice* device,
    PalDescriptorPool* pool,
    PalDescriptorSetLayout* layout,
    PalDescriptorSet** set)
{
    (void)device;

    DescriptorPoolD3D12* poolDx = (DescriptorPoolD3D12*)pool;
    DescriptorSetLayoutD3D12* layoutDx = (DescriptorSetLayoutD3D12*)layout;
    DescriptorSetD3D12* setDx = nullptr;

    PalBool poolIndexed = (poolDx->flags != PAL_DESCRIPTOR_INDEXING_FLAG_NONE);
    PalBool layoutIndexed = (layoutDx->flags != PAL_DESCRIPTOR_INDEXING_FLAG_NONE);
    if (poolIndexed != layoutIndexed) {
        return palMakeResult(PAL_RESULT_CODE_INVALID_OPERATION, PAL_RESULT_SOURCE_D3D12, 0);
    }

    uint32_t storageImageCount = 0;
    uint32_t samplerCount = 0;
    uint32_t storageBufferCount = 0;
    uint32_t uniformBufferCount = 0;
    uint32_t sampledImageCount = 0;
    uint32_t tlasCount = 0;

    for (uint32_t i = 0; i < layoutDx->bindingCount; i++) {
        DescriptorSetBinding* binding = &layoutDx->bindings[i];

        if (binding->type == PAL_DESCRIPTOR_TYPE_SAMPLER) {
            samplerCount += binding->range.NumDescriptors;

        } else if (binding->type == PAL_DESCRIPTOR_TYPE_STORAGE_BUFFER) {
            storageBufferCount += binding->range.NumDescriptors;

        } else if (binding->type == PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE) {
            storageImageCount += binding->range.NumDescriptors;

        } else if (binding->type == PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER) {
            uniformBufferCount += binding->range.NumDescriptors;

        } else if (binding->type == PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE) {
            sampledImageCount += binding->range.NumDescriptors;

        } else if (binding->type == PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE) {
            tlasCount += binding->range.NumDescriptors;
        }
    }

    if (poolDx->usedSets + 1 > poolDx->maxSets) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    DescriptorHeapLimits* limits = &poolDx->limits;
    if (limits->usedAs + tlasCount > limits->maxAs ||
        limits->usedSampledImages + sampledImageCount > limits->maxSampledImages ||
        limits->usedSamplers + samplerCount > limits->maxSamplers ||
        limits->usedStorageBuffers + storageBufferCount > limits->maxStorageBuffers ||
        limits->usedStorageImages + storageImageCount > limits->maxStorageImages ||
        limits->usedUniformBuffers + uniformBufferCount > limits->maxUniformBuffers) {
        return palMakeResult(PAL_RESULT_CODE_OUT_OF_MEMORY, PAL_RESULT_SOURCE_D3D12, 0);
    }

    setDx = &poolDx->sets[poolDx->usedSets++];
    setDx->resourceOffset = poolDx->resourceHeap.nextOffset;
    setDx->samplerOffset = poolDx->samplerHeap.nextOffset;
    setDx->layout = layoutDx;
    setDx->pool = poolDx;

    uint32_t totalDescriptors = tlasCount + storageBufferCount + uniformBufferCount;
    totalDescriptors += sampledImageCount + storageImageCount;
    poolDx->resourceHeap.nextOffset += totalDescriptors;
    poolDx->samplerHeap.nextOffset += samplerCount;

    limits->usedAs += tlasCount;
    limits->usedSampledImages += sampledImageCount;
    limits->usedSamplers += samplerCount;
    limits->usedStorageBuffers += storageBufferCount;
    limits->usedStorageImages += storageImageCount;
    limits->usedUniformBuffers += uniformBufferCount;

    *set = (PalDescriptorSet*)setDx;
    return PAL_RESULT_SUCCESS;
}

PalResult PAL_CALL updateDescriptorSetD3D12(
    PalDevice* device,
    uint32_t count,
    const PalDescriptorSetWriteInfo* infos)
{
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    for (uint32_t i = 0; i < count; i++) {
        const PalDescriptorSetWriteInfo* info = &infos[i];
        DescriptorSetD3D12* set = (DescriptorSetD3D12*)info->descriptorSet;
        DescriptorPoolD3D12* pool = set->pool;
        DescriptorSetLayoutD3D12* layout = set->layout;

        if (info->layoutBindingIndex >= layout->bindingCount) {
            return palMakeResult(PAL_RESULT_CODE_INVALID_ARGUMENT, PAL_RESULT_SOURCE_D3D12, 0);
        }

        DescriptorSetBinding* binding = &layout->bindings[info->layoutBindingIndex];
        DescriptorHeap* heap = nullptr;
        uint32_t index = 0;
        uint32_t bindingOffset = binding->range.OffsetInDescriptorsFromTableStart;

        if (binding->type == PAL_DESCRIPTOR_TYPE_SAMPLER) {
            heap = &pool->samplerHeap;
            index = set->samplerOffset + bindingOffset + info->arrayElement;
        } else {
            heap = &pool->resourceHeap;
            index = set->resourceOffset + bindingOffset + info->arrayElement;
        }

        for (uint32_t j = 0; j < info->descriptorCount; j++) {
            D3D12_CPU_DESCRIPTOR_HANDLE dst;
            dst.ptr = getDescriptorHandleD3D12(index + j, heap->incrementSize, heap->cpuBase);

            if (info->descriptorType == PAL_DESCRIPTOR_TYPE_SAMPLER) {
                if (info->samplerInfos) {
                    SamplerD3D12* sampler = (SamplerD3D12*)info->samplerInfos[j].sampler;
                    deviceDx->handle->lpVtbl->CreateSampler(deviceDx->handle, &sampler->desc, dst);

                } else {
                    D3D12_SAMPLER_DESC desc = {0};
                    desc.MaxAnisotropy = 1;
                    desc.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
                    desc.BorderColor[3] = 1.0f;

                    desc.AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
                    desc.AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
                    desc.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
                    desc.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
                    deviceDx->handle->lpVtbl->CreateSampler(deviceDx->handle, &desc, dst);
                }

            } else if (info->descriptorType == PAL_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE) {
                D3D12_SHADER_RESOURCE_VIEW_DESC desc = {0};
                desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
                desc.ViewDimension = D3D12_SRV_DIMENSION_RAYTRACING_ACCELERATION_STRUCTURE;

                if (info->tlasInfos) {
                    AccelerationStructureD3D12* tlas = nullptr;
                    tlas = (AccelerationStructureD3D12*)info->tlasInfos[j].tlas;
                    desc.RaytracingAccelerationStructure.Location = tlas->address;
                }

                deviceDx->handle->lpVtbl->CreateShaderResourceView(deviceDx->handle, nullptr, &desc, dst);

            } else if (info->descriptorType == PAL_DESCRIPTOR_TYPE_SAMPLED_IMAGE) {
                D3D12_SHADER_RESOURCE_VIEW_DESC desc = {0};
                desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

                PalImageSubresourceRange range = {0};
                PalImageViewType type;
                ID3D12Resource* handle = nullptr;

                if (info->imageViewInfos) {
                    ImageViewD3D12* imageView = (ImageViewD3D12*)info->imageViewInfos[j].imageView;
                    DXGI_FORMAT srvFormat = imageView->format;
                    if (srvFormat == DXGI_FORMAT_D32_FLOAT) {
                        srvFormat = DXGI_FORMAT_R32_FLOAT;
                    } else if (srvFormat == DXGI_FORMAT_D16_UNORM) {
                        srvFormat = DXGI_FORMAT_R16_UNORM;
                    } else if (srvFormat == DXGI_FORMAT_D24_UNORM_S8_UINT) {
                        srvFormat = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
                    } else if (srvFormat == DXGI_FORMAT_D32_FLOAT_S8X24_UINT) {
                        srvFormat = DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS;
                    }

                    desc.Format = srvFormat;
                    type = imageView->type;
                    range = imageView->range;
                    handle = imageView->image->handle;

                } else {
                    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                    type = PAL_IMAGE_VIEW_TYPE_2D;
                    range.mipLevelCount = 1;
                    range.layerArrayCount = 1;
                    range.aspect = PAL_IMAGE_ASPECT_COLOR;
                }

                fillSubresourceD3D12(DESC_TYPE_SRV, type, &range, &desc);
                deviceDx->handle->lpVtbl->CreateShaderResourceView(deviceDx->handle, handle, &desc, dst);

            } else if (info->descriptorType == PAL_DESCRIPTOR_TYPE_STORAGE_IMAGE) {
                D3D12_UNORDERED_ACCESS_VIEW_DESC desc = {0};
                PalImageSubresourceRange range = {0};
                PalImageViewType type;
                ID3D12Resource* handle = nullptr;

                if (info->imageViewInfos) {
                    ImageViewD3D12* imageView = (ImageViewD3D12*)info->imageViewInfos[j].imageView;
                    desc.Format = imageView->format;
                    type = imageView->type;
                    range = imageView->range;
                    handle = imageView->image->handle;

                } else {
                    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
                    type = PAL_IMAGE_VIEW_TYPE_2D;
                    range.mipLevelCount = 1;
                    range.layerArrayCount = 1;
                    range.aspect = PAL_IMAGE_ASPECT_COLOR;
                }

                fillSubresourceD3D12(DESC_TYPE_UAV, type, &range, &desc);
                deviceDx->handle->lpVtbl->CreateUnorderedAccessView(deviceDx->handle, handle, nullptr, &desc, dst);

            } else if (info->descriptorType == PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER) {
                D3D12_CONSTANT_BUFFER_VIEW_DESC desc = {0};
                D3D12_GPU_VIRTUAL_ADDRESS address = 0;

                if (info->bufferInfos) {
                    const PalDescriptorBufferInfo* bufferInfo = &info->bufferInfos[j];
                    BufferD3D12* buffer = (BufferD3D12*)bufferInfo->buffer;
                    desc.SizeInBytes = (UINT)alignUp(bufferInfo->size, 256);
                    address = buffer->handle->lpVtbl->GetGPUVirtualAddress(buffer->handle);
                    desc.BufferLocation = address + bufferInfo->offset;
                }

                deviceDx->handle->lpVtbl->CreateConstantBufferView(deviceDx->handle, &desc, dst);

            } else {
                D3D12_UNORDERED_ACCESS_VIEW_DESC desc = {0};
                desc.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;

                ID3D12Resource* handle = nullptr;
                if (info->bufferInfos) {
                    const PalDescriptorBufferInfo* bufferInfo = &info->bufferInfos[j];
                    BufferD3D12* buffer = (BufferD3D12*)bufferInfo->buffer;

                    uint32_t stride = 4;
                    if (bufferInfo->stride) {
                        stride = (UINT)bufferInfo->stride;
                        desc.Buffer.StructureByteStride = stride;
                    } else {
                        desc.Format = DXGI_FORMAT_R32_TYPELESS;
                        desc.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
                    }

                    handle = buffer->handle;
                    desc.Buffer.FirstElement = (UINT)bufferInfo->offset / stride;
                    desc.Buffer.NumElements = (UINT)bufferInfo->size / stride;
                }

                deviceDx->handle->lpVtbl->CreateUnorderedAccessView(deviceDx->handle, handle, nullptr, &desc, dst);
            }
        }
    }
    return PAL_RESULT_SUCCESS;
}

void PAL_CALL queryDescriptorIndexingCapabilitiesD3D12(
    PalDevice* device,
    PalDescriptorIndexingCapabilities* caps)
{
    DeviceD3D12* deviceDx = (DeviceD3D12*)device;
    caps->flags = PAL_DESCRIPTOR_INDEXING_FLAG_NON_UNIFORM_INDEXING;
    caps->flags |= PAL_DESCRIPTOR_INDEXING_FLAG_UPDATE_AFTER_BIND;
    getDescriptorTierLimitsD3D12(deviceDx->handle, nullptr, caps);
}

#endif // PAL_HAS_D3D12_BACKEND