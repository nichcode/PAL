
#ifndef ABI_DUMP_GRAPHICS_H
#define ABI_DUMP_GRAPHICS_H

#include "helpers.h"

PalBool adapterInfoStruct(void);
PalBool imageCapabilitiesStruct(void);
PalBool resourceCapabilitiesStruct(void);
PalBool computeCapabilitiesStruct(void);
PalBool viewportCapabilitiesStruct(void);

PalBool adapterCapabilitiesStruct(void);
PalBool formatInfoStruct(void);
PalBool samplerAnisotropyCapabilitiesStruct(void);
PalBool multiViewCapabilitiesStruct(void);
PalBool multiViewportCapabilitiesStruct(void);

PalBool depthStencilCapabilitiesStruct(void);
PalBool fragmentShadingRateCapabilitiesStruct(void);
PalBool meshCapabilitiesStruct(void);
PalBool rayTracingCapabilitiesStruct(void);
PalBool descriptorIndexingCapabilitiesStruct(void);

PalBool memoryRequirementsStruct(void);
PalBool shaderEntryInfoStruct(void);
PalBool shaderCreateInfoStruct(void);
PalBool surfaceCapabilitiesStruct(void);
PalBool swapchainNextImageInfoStruct(void);

PalBool swapchainCreateInfoStruct(void);
PalBool imageInfoStruct(void);
PalBool imageSubresourceRangeStruct(void);
PalBool bufferImageCopyInfoStruct(void);
PalBool imageCopyInfoStruct(void);

PalBool imageCreateInfoStruct(void);
PalBool imageViewCreateInfoStruct(void);
PalBool samplerCreateInfoStruct(void);
PalBool imageStagingRequirementsStruct(void);
PalBool bufferCopyInfoStruct(void);

PalBool drawIndirectDataStruct(void);
PalBool drawIndexedIndirectDataStruct(void);
PalBool dispatchIndirectDataStruct(void);
PalBool accelerationStructureInstanceStruct(void);
PalBool accelerationStructureBuildSizeStruct(void);

PalBool geometryDataTriangleStruct(void);
PalBool geometryDataAABBSStruct(void);
PalBool geometryStruct(void);
PalBool accelerationStructureBuildInfoStruct(void);
PalBool accelerationStructureCreateInfoStruct(void);

PalBool vertexAttributeStruct(void);
PalBool vertexLayoutStruct(void);
PalBool rasterizerStateStruct(void);
PalBool multisampleStateStruct(void);
PalBool stencilOpStateStruct(void);

PalBool depthStencilStateStruct(void);
PalBool colorBlendAttachmentStruct(void);
PalBool fragmentShadingRateStateStruct(void);
PalBool pushConstantInfoStruct(void);
PalBool pipelineLayoutCreateInfoStruct(void);

PalBool graphicsPipelineCreateInfoStruct(void);
PalBool computePipelineCreateInfoStruct(void);
PalBool rayTracingShaderGroupCreateInfoStruct(void);
PalBool rayTracingPipelineCreateInfoStruct(void);
PalBool descriptorSetLayoutBindingStruct(void);

PalBool descriptorPoolBindingSizeStruct(void);
PalBool descriptorBufferInfoStruct(void);
PalBool descriptorImageViewInfoStruct(void);
PalBool descriptorSamplerInfoStruct(void);
PalBool descriptorTLASInfoStruct(void);

PalBool descriptorSetWriteInfoStruct(void);
PalBool descriptorSetLayoutCreateInfoStruct(void);
PalBool descriptorPoolCreateInfoStruct(void);
PalBool shaderBindingTableRecordInfoStruct(void);
PalBool shaderBindingTableCreateInfoStruct(void);

PalBool commandBufferSubmitInfoStruct(void);
PalBool clearValueStruct(void);
PalBool attachmentDescStruct(void);
PalBool viewportStruct(void);
PalBool rect2DStruct(void);

PalBool renderingInfoStruct(void);
PalBool renderingLayoutInfoStruct(void);
PalBool workGroupBuildDataStruct(void);
PalBool workGroupInfoStruct(void);
PalBool barrierInfoStruct(void);

PalBool graphicsBackendVtable1Struct(void);
PalBool graphicsBackendVtable2Struct(void);
PalBool graphicsBackendVtable3Struct(void);
PalBool graphicsDebuggerStruct(void);
PalBool graphicsBackendInfoStruct(void);

#endif // ABI_DUMP_GRAPHICS_H