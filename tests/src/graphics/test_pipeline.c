#include "helper.h"

static PalBool createTestShaderFromFile(
    PalDevice* device,
    const char* path,
    const char* entryName,
    PalShaderStage stage,
    PalShader** shader)
{
    uint32_t codeSize = 0;
    void* code = loadTestShaderFile(path, &codeSize);
    if (!code) {
        return PAL_FALSE;
    }

    PalShaderEntryInfo entry = {0};
    entry.entryName = entryName;
    entry.stage = stage;
    entry.patchControlPoints = 0;

    PalShaderCreateInfo createInfo = {0};
    createInfo.code = code;
    createInfo.entries = &entry;
    createInfo.codeSize = codeSize;
    createInfo.entryCount = 1;

    PalResult result = palCreateShader(device, &createInfo, shader);
    palFree(nullptr, code);

    if (result != PAL_RESULT_SUCCESS || !*shader) {
        logResultError("Failed to create shader from file", result);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testPipelineLayoutLifecycle(GraphicsTestEnv* env)
{
    PalPipelineLayoutCreateInfo emptyInfo = {0};
    emptyInfo.descriptorSetLayouts = nullptr;
    emptyInfo.descriptorSetLayoutCount = 0;
    emptyInfo.usePushConstant = PAL_FALSE;

    PalPipelineLayout* emptyLayout = nullptr;
    PalResult result = palCreatePipelineLayout(env->device, &emptyInfo, &emptyLayout);
    if (result != PAL_RESULT_SUCCESS || !emptyLayout) {
        logResultError("Failed to create empty pipeline layout", result);
        return PAL_FALSE;
    }

    palDestroyPipelineLayout(emptyLayout);

    PalDescriptorSetLayoutBinding binding = {0};
    binding.descriptorCount = 1;
    binding.descriptorType = PAL_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

    PalDescriptorSetLayoutCreateInfo setLayoutInfo = {0};
    setLayoutInfo.bindings = &binding;
    setLayoutInfo.flags = PAL_DESCRIPTOR_INDEXING_FLAG_NONE;
    setLayoutInfo.bindingCount = 1;

    PalDescriptorSetLayout* setLayout = nullptr;
    result = palCreateDescriptorSetLayout(env->device, &setLayoutInfo, &setLayout);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create descriptor set layout for pipeline layout", result);
        return PAL_FALSE;
    }

    PalAdapterCapabilities caps = {0};
    palGetAdapterCapabilities(env->adapter, &caps);

    PalPipelineLayoutCreateInfo fullInfo = {0};
    fullInfo.descriptorSetLayouts = &setLayout;
    fullInfo.descriptorSetLayoutCount = 1;
    if (caps.maxPushConstantSize >= 16) {
        fullInfo.usePushConstant = PAL_TRUE;
        fullInfo.pushConstantInfo.offset = 0;
        fullInfo.pushConstantInfo.size = 16;
    }

    PalPipelineLayout* fullLayout = nullptr;
    result = palCreatePipelineLayout(env->device, &fullInfo, &fullLayout);
    if (result != PAL_RESULT_SUCCESS || !fullLayout) {
        logResultError("Failed to create pipeline layout with descriptor set and push constants", result);
        palDestroyDescriptorSetLayout(setLayout);
        return PAL_FALSE;
    }

    palDestroyPipelineLayout(fullLayout);
    palDestroyDescriptorSetLayout(setLayout);
    return PAL_TRUE;
}

static PalBool testCreateComputeAndGraphicsPipelines(GraphicsTestEnv* env)
{
    PalAdapterInfo adapterInfo = {0};
    palGetAdapterInfo(env->adapter, &adapterInfo);

    const char* computePath = nullptr;
    const char* vertPath = nullptr;
    const char* fragPath = nullptr;

    if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_SPIRV) {
        computePath = "shaders/compute.spv";
        vertPath = "shaders/triangle.vert.spv";
        fragPath = "shaders/triangle.frag.spv";

    } else if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_DXIL) {
        computePath = "shaders/compute.dxil";
        vertPath = "shaders/triangle.vert.dxil";
        fragPath = "shaders/triangle.frag.dxil";

    } else {
        return PAL_TRUE;
    }

    PalPipelineLayoutCreateInfo layoutInfo = {0};
    PalPipelineLayout* layout = nullptr;
    PalResult result = palCreatePipelineLayout(env->device, &layoutInfo, &layout);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create pipeline layout", result);
        return PAL_FALSE;
    }

    // create and destroy compute pipeline
    PalShader* computeShader = nullptr;
    if (!createTestShaderFromFile(env->device, computePath, "main", PAL_SHADER_STAGE_COMPUTE, &computeShader)) {
        palDestroyPipelineLayout(layout);
        return PAL_FALSE;
    }

    PalComputePipelineCreateInfo computeInfo = {0};
    computeInfo.pipelineLayout = layout;
    computeInfo.computeShader = computeShader;

    PalPipeline* computePipeline = nullptr;
    result = palCreateComputePipeline(env->device, &computeInfo, &computePipeline);
    if (result != PAL_RESULT_SUCCESS || !computePipeline) {
        logResultError("Failed to create compute pipeline", result);
        palDestroyShader(computeShader);
        palDestroyPipelineLayout(layout);
        return PAL_FALSE;
    }

    palDestroyPipeline(computePipeline);
    palDestroyShader(computeShader);

    // create and destroy graphics pipeline
    PalShader* vertShader = nullptr;
    if (!createTestShaderFromFile(env->device, vertPath, "main", PAL_SHADER_STAGE_VERTEX, &vertShader)) {
        palDestroyPipelineLayout(layout);
        return PAL_FALSE;
    }

    PalShader* fragShader = nullptr;
    if (!createTestShaderFromFile(env->device, fragPath, "main", PAL_SHADER_STAGE_FRAGMENT, &fragShader)) {
        palDestroyShader(vertShader);
        palDestroyPipelineLayout(layout);
        return PAL_FALSE;
    }

    PalShader* shaders[2] = {vertShader, fragShader};

    PalColorBlendAttachment blendAttachment = {0};
    blendAttachment.enableBlend = PAL_FALSE;
    blendAttachment.colorWriteMask = PAL_COLOR_MASK_RED | PAL_COLOR_MASK_GREEN | PAL_COLOR_MASK_BLUE |
                                     PAL_COLOR_MASK_ALPHA;

    PalRasterizerState rasterizerState = {0};
    rasterizerState.polygonMode = PAL_POLYGON_MODE_FILL;
    rasterizerState.cullMode = PAL_CULL_MODE_BACK;
    rasterizerState.frontFace = PAL_FRONT_FACE_COUNTER_CLOCKWISE;

    PalMultisampleState multisampleState = {0};
    multisampleState.sampleCount = PAL_SAMPLE_COUNT_1;

    PalDepthStencilState depthStencilState = {0};
    depthStencilState.enableDepthTest = PAL_FALSE;
    depthStencilState.enableDepthWrite = PAL_FALSE;
    depthStencilState.compareOp = PAL_COMPARE_OP_ALWAYS;

    PalFormat colorFormat = PAL_FORMAT_R8G8B8A8_UNORM;
    PalRenderingLayoutInfo renderingLayout = {0};
    renderingLayout.colorAttachmentsFormat = &colorFormat;
    renderingLayout.colorAttachentCount = 1;
    renderingLayout.viewCount = 1;
    renderingLayout.sampleCount = PAL_SAMPLE_COUNT_1;
    renderingLayout.flags = PAL_RENDERING_FLAG_NONE;
    renderingLayout.depthStencilAttachmentFormat = PAL_FORMAT_UNDEFINED;
    renderingLayout.fragmentShadingRateAttachmentFormat = PAL_FORMAT_UNDEFINED;

    PalGraphicsPipelineCreateInfo gfxInfo = {0};
    gfxInfo.pipelineLayout = layout;
    gfxInfo.shaders = shaders;
    gfxInfo.colorBlendAttachments = &blendAttachment;
    gfxInfo.rasterizerState = &rasterizerState;
    gfxInfo.multisampleState = &multisampleState;
    gfxInfo.depthStencilState = &depthStencilState;
    gfxInfo.renderingLayout = &renderingLayout;
    gfxInfo.colorBlendAttachmentCount = 1;
    gfxInfo.shaderCount = 2;
    gfxInfo.indexType = PAL_INDEX_TYPE_UINT32;
    gfxInfo.topology = PAL_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    PalPipeline* graphicsPipeline = nullptr;
    result = palCreateGraphicsPipeline(env->device, &gfxInfo, &graphicsPipeline);
    if (result != PAL_RESULT_SUCCESS || !graphicsPipeline) {
        logResultError("Failed to create graphics pipeline", result);
        palDestroyShader(fragShader);
        palDestroyShader(vertShader);
        palDestroyPipelineLayout(layout);
        return PAL_FALSE;
    }

    palDestroyPipeline(graphicsPipeline);
    palDestroyShader(fragShader);
    palDestroyShader(vertShader);
    palDestroyPipelineLayout(layout);
    return PAL_TRUE;
}

static PalBool testCreateRayTracingPipeline(GraphicsTestEnv* env)
{
    PalAdapterFeatures features = palGetAdapterFeatures(env->adapter);
    if (!(features & PAL_ADAPTER_FEATURE_RAY_TRACING)) {
        return PAL_TRUE;
    }

    PalAdapterInfo adapterInfo = {0};
    palGetAdapterInfo(env->adapter, &adapterInfo);

    const char* raygenPath = nullptr;
    const char* missPath = nullptr;
    const char* closestHitPath = nullptr;

    if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_SPIRV) {
        raygenPath = "shaders/raygen.spv";
        missPath = "shaders/miss.spv";
        closestHitPath = "shaders/closesthit.spv";

    } else if (adapterInfo.shaderFormats & PAL_SHADER_FORMAT_DXIL) {
        raygenPath = "shaders/raygen.dxil";
        missPath = "shaders/miss.dxil";
        closestHitPath = "shaders/closesthit.dxil";

    } else {
        return PAL_TRUE;
    }

    PalPipelineLayoutCreateInfo layoutInfo = {0};
    PalPipelineLayout* layout = nullptr;
    PalResult result = palCreatePipelineLayout(env->device, &layoutInfo, &layout);
    if (result != PAL_RESULT_SUCCESS) {
        logResultError("Failed to create pipeline layout for ray tracing pipeline", result);
        return PAL_FALSE;
    }

    PalShader* raygenShader = nullptr;
    if (!createTestShaderFromFile(env->device, raygenPath, "main", PAL_SHADER_STAGE_RAYGEN, &raygenShader)) {
        palDestroyPipelineLayout(layout);
        return PAL_FALSE;
    }

    PalShader* missShader = nullptr;
    if (!createTestShaderFromFile(env->device, missPath, "main", PAL_SHADER_STAGE_MISS, &missShader)) {
        palDestroyShader(raygenShader);
        palDestroyPipelineLayout(layout);
        return PAL_FALSE;
    }

    PalShader* closestHitShader = nullptr;
    if (!createTestShaderFromFile(
            env->device,
            closestHitPath,
            "main",
            PAL_SHADER_STAGE_CLOSEST_HIT,
            &closestHitShader)) {
        palDestroyShader(missShader);
        palDestroyShader(raygenShader);
        palDestroyPipelineLayout(layout);
        return PAL_FALSE;
    }

    PalShader* shaders[3] = {raygenShader, missShader, closestHitShader};

    // shader group array must follow order [raygen][miss][hitgroup][callable]
    PalRayTracingShaderGroupCreateInfo groups[3] = {0};

    // group 0: Raygen
    groups[0].type = PAL_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL;
    groups[0].generalShaderIndex = 0;
    groups[0].generalShaderEntryIndex = 0;
    groups[0].closestHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[0].anyHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[0].intersectionShaderIndex = PAL_UNUSED_SHADER_INDEX;

    // group 1: Miss
    groups[1].type = PAL_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL;
    groups[1].generalShaderIndex = 1;
    groups[1].generalShaderEntryIndex = 0;
    groups[1].closestHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[1].anyHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[1].intersectionShaderIndex = PAL_UNUSED_SHADER_INDEX;

    // group 2: Triangles Hit Group
    groups[2].type = PAL_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT;
    groups[2].generalShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[2].closestHitShaderIndex = 2;
    groups[2].closestHitShaderEntryIndex = 0;
    groups[2].anyHitShaderIndex = PAL_UNUSED_SHADER_INDEX;
    groups[2].intersectionShaderIndex = PAL_UNUSED_SHADER_INDEX;

    PalRayTracingCapabilities rtCaps = {0};
    palQueryRayTracingCapabilities(env->device, &rtCaps);

    PalRayTracingPipelineCreateInfo rtInfo = {0};
    rtInfo.pipelineLayout = layout;
    rtInfo.shaderGroups = groups;
    rtInfo.shaders = shaders;
    rtInfo.shaderGroupCount = 3;
    rtInfo.shaderCount = 3;
    rtInfo.maxRecursionDepth = (rtCaps.maxRecursionDepth > 0) ? 1 : 0;
    rtInfo.maxAttributeSize = (rtCaps.maxHitAttributeSize >= 8) ? 8 : rtCaps.maxHitAttributeSize;
    rtInfo.maxPayloadSize = (rtCaps.maxPayloadSize >= 16) ? 16 : rtCaps.maxPayloadSize;
    rtInfo.reserved = 0;

    PalPipeline* rtPipeline = nullptr;
    result = palCreateRayTracingPipeline(env->device, &rtInfo, &rtPipeline);
    if (result != PAL_RESULT_SUCCESS || !rtPipeline) {
        logResultError("Failed to create ray tracing pipeline", result);
        palDestroyShader(closestHitShader);
        palDestroyShader(missShader);
        palDestroyShader(raygenShader);
        palDestroyPipelineLayout(layout);
        return PAL_FALSE;
    }

    palDestroyPipeline(rtPipeline);
    palDestroyShader(closestHitShader);
    palDestroyShader(missShader);
    palDestroyShader(raygenShader);
    palDestroyPipelineLayout(layout);
    return PAL_TRUE;
}

static PalBool testFeatureCapabilitiesQueries(GraphicsTestEnv* env)
{
    PalAdapterFeatures features = palGetAdapterFeatures(env->adapter);

    if (features & PAL_ADAPTER_FEATURE_MULTI_VIEW) {
        PalMultiViewCapabilities multiViewCaps = {0};
        palQueryMultiViewCapabilities(env->device, &multiViewCaps);
    }

    if (features & PAL_ADAPTER_FEATURE_MULTI_VIEWPORT) {
        PalMultiViewportCapabilities multiViewportCaps = {0};
        palQueryMultiViewportCapabilities(env->device, &multiViewportCaps);
    }

    if (features & PAL_ADAPTER_FEATURE_DEPTH_STENCIL_RESOLVE) {
        PalDepthStencilCapabilities depthStencilCaps = {0};
        palQueryDepthStencilCapabilities(env->device, &depthStencilCaps);
    }

    if (features & PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE) {
        PalFragmentShadingRateCapabilities fsrCaps = {0};
        palQueryFragmentShadingRateCapabilities(env->device, &fsrCaps);
    }

    if (features & PAL_ADAPTER_FEATURE_RAY_TRACING) {
        PalRayTracingCapabilities rtCaps = {0};
        palQueryRayTracingCapabilities(env->device, &rtCaps);
    }

    return PAL_TRUE;
}

static PalBool testInvalidArguments(GraphicsTestEnv* env)
{
    PalPipelineLayoutCreateInfo layoutInfo = {0};
    PalPipelineLayout* layout = nullptr;

    PalResult result = palCreatePipelineLayout(nullptr, &layoutInfo, &layout);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreatePipelineLayout");
        return PAL_FALSE;
    }

    result = palCreatePipelineLayout(env->device, nullptr, &layout);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palCreatePipelineLayout");
        return PAL_FALSE;
    }

    result = palCreatePipelineLayout(env->device, &layoutInfo, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr layout output");
        return PAL_FALSE;
    }

    PalGraphicsPipelineCreateInfo gfxInfo = {0};
    PalPipeline* pipeline = nullptr;

    result = palCreateGraphicsPipeline(nullptr, &gfxInfo, &pipeline);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateGraphicsPipeline");
        return PAL_FALSE;
    }

    result = palCreateGraphicsPipeline(env->device, nullptr, &pipeline);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palCreateGraphicsPipeline");
        return PAL_FALSE;
    }

    result = palCreateGraphicsPipeline(env->device, &gfxInfo, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(
            nullptr,
            "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr pipeline output in palCreateGraphicsPipeline");
        return PAL_FALSE;
    }

    PalComputePipelineCreateInfo computeInfo = {0};

    result = palCreateComputePipeline(nullptr, &computeInfo, &pipeline);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateComputePipeline");
        return PAL_FALSE;
    }

    result = palCreateComputePipeline(env->device, nullptr, &pipeline);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(nullptr, "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palCreateComputePipeline");
        return PAL_FALSE;
    }

    result = palCreateComputePipeline(env->device, &computeInfo, nullptr);
    if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
        palLog(
            nullptr,
            "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr pipeline output in palCreateComputePipeline");
        return PAL_FALSE;
    }

    PalAdapterFeatures features = palGetAdapterFeatures(env->adapter);
    if (features & PAL_ADAPTER_FEATURE_RAY_TRACING) {
        PalRayTracingPipelineCreateInfo rtInfo = {0};

        result = palCreateRayTracingPipeline(nullptr, &rtInfo, &pipeline);
        if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
            palLog(
                nullptr,
                "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr device in palCreateRayTracingPipeline");
            return PAL_FALSE;
        }

        result = palCreateRayTracingPipeline(env->device, nullptr, &pipeline);
        if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
            palLog(
                nullptr,
                "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr info in palCreateRayTracingPipeline");
            return PAL_FALSE;
        }

        result = palCreateRayTracingPipeline(env->device, &rtInfo, nullptr);
        if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
            palLog(
                nullptr,
                "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for nullptr pipeline output in palCreateRayTracingPipeline");
            return PAL_FALSE;
        }

        rtInfo.reserved = 1;
        result = palCreateRayTracingPipeline(env->device, &rtInfo, &pipeline);
        if (palGetResultCode(result) != PAL_RESULT_CODE_INVALID_ARGUMENT) {
            palLog(
                nullptr,
                "Expected PAL_RESULT_CODE_INVALID_ARGUMENT for non-zero reserved in palCreateRayTracingPipeline");
            return PAL_FALSE;
        }
    }

    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running pipeline test...");

    const PalAdapterFeatures desiredFeatures = PAL_ADAPTER_FEATURE_MULTI_VIEW | PAL_ADAPTER_FEATURE_MULTI_VIEWPORT |
                                               PAL_ADAPTER_FEATURE_DEPTH_STENCIL_RESOLVE |
                                               PAL_ADAPTER_FEATURE_FRAGMENT_SHADING_RATE |
                                               PAL_ADAPTER_FEATURE_RAY_TRACING;

    GraphicsTestEnv env;
    if (!createGraphicsTestEnv(0, PAL_QUEUE_TYPE_GRAPHICS, PAL_FALSE, &env)) {
        return -1;
    }

    if (!env.supported) {
        return 0;
    }

    PalAdapterFeatures supportedFeatures = palGetAdapterFeatures(env.adapter) & desiredFeatures;
    destroyGraphicsTestEnv(&env);

    if (!createGraphicsTestEnv(supportedFeatures, PAL_QUEUE_TYPE_GRAPHICS, PAL_FALSE, &env)) {
        return -1;
    }

    if (!env.supported) {
        return 0;
    }

    int ret = 0;

    if (!testPipelineLayoutLifecycle(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testCreateComputeAndGraphicsPipelines(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testCreateRayTracingPipeline(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testFeatureCapabilitiesQueries(&env)) {
        ret = -1;
        goto cleanup;
    }

    if (!testInvalidArguments(&env)) {
        ret = -1;
        goto cleanup;
    }

cleanup:
    destroyGraphicsTestEnv(&env);
    return ret;
}