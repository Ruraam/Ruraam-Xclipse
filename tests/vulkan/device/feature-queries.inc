    FEATURE("VkPhysicalDeviceFeatures", robustBufferAccess, base.features);
    FEATURE("VkPhysicalDeviceFeatures", fullDrawIndexUint32, base.features);
    FEATURE("VkPhysicalDeviceFeatures", imageCubeArray, base.features);
    FEATURE("VkPhysicalDeviceFeatures", independentBlend, base.features);
    FEATURE("VkPhysicalDeviceFeatures", geometryShader, base.features);
    FEATURE("VkPhysicalDeviceFeatures", tessellationShader, base.features);
    FEATURE("VkPhysicalDeviceFeatures", sampleRateShading, base.features);
    FEATURE("VkPhysicalDeviceFeatures", dualSrcBlend, base.features);
    FEATURE("VkPhysicalDeviceFeatures", logicOp, base.features);
    FEATURE("VkPhysicalDeviceFeatures", multiDrawIndirect, base.features);
    FEATURE("VkPhysicalDeviceFeatures", drawIndirectFirstInstance, base.features);
    FEATURE("VkPhysicalDeviceFeatures", depthClamp, base.features);
    FEATURE("VkPhysicalDeviceFeatures", depthBiasClamp, base.features);
    FEATURE("VkPhysicalDeviceFeatures", fillModeNonSolid, base.features);
    FEATURE("VkPhysicalDeviceFeatures", depthBounds, base.features);
    FEATURE("VkPhysicalDeviceFeatures", wideLines, base.features);
    FEATURE("VkPhysicalDeviceFeatures", largePoints, base.features);
    FEATURE("VkPhysicalDeviceFeatures", alphaToOne, base.features);
    FEATURE("VkPhysicalDeviceFeatures", multiViewport, base.features);
    FEATURE("VkPhysicalDeviceFeatures", samplerAnisotropy, base.features);
    FEATURE("VkPhysicalDeviceFeatures", textureCompressionETC2, base.features);
    FEATURE("VkPhysicalDeviceFeatures", textureCompressionASTC_LDR, base.features);
    FEATURE("VkPhysicalDeviceFeatures", textureCompressionBC, base.features);
    FEATURE("VkPhysicalDeviceFeatures", occlusionQueryPrecise, base.features);
    FEATURE("VkPhysicalDeviceFeatures", pipelineStatisticsQuery, base.features);
    FEATURE("VkPhysicalDeviceFeatures", vertexPipelineStoresAndAtomics, base.features);
    FEATURE("VkPhysicalDeviceFeatures", fragmentStoresAndAtomics, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderTessellationAndGeometryPointSize, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderImageGatherExtended, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderStorageImageExtendedFormats, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderStorageImageMultisample, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderStorageImageReadWithoutFormat, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderStorageImageWriteWithoutFormat, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderUniformBufferArrayDynamicIndexing, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderSampledImageArrayDynamicIndexing, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderStorageBufferArrayDynamicIndexing, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderStorageImageArrayDynamicIndexing, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderClipDistance, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderCullDistance, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderFloat64, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderInt64, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderInt16, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderResourceResidency, base.features);
    FEATURE("VkPhysicalDeviceFeatures", shaderResourceMinLod, base.features);
    FEATURE("VkPhysicalDeviceFeatures", sparseBinding, base.features);
    FEATURE("VkPhysicalDeviceFeatures", sparseResidencyBuffer, base.features);
    FEATURE("VkPhysicalDeviceFeatures", sparseResidencyImage2D, base.features);
    FEATURE("VkPhysicalDeviceFeatures", sparseResidencyImage3D, base.features);
    FEATURE("VkPhysicalDeviceFeatures", sparseResidency2Samples, base.features);
    FEATURE("VkPhysicalDeviceFeatures", sparseResidency4Samples, base.features);
    FEATURE("VkPhysicalDeviceFeatures", sparseResidency8Samples, base.features);
    FEATURE("VkPhysicalDeviceFeatures", sparseResidency16Samples, base.features);
    FEATURE("VkPhysicalDeviceFeatures", sparseResidencyAliased, base.features);
    FEATURE("VkPhysicalDeviceFeatures", variableMultisampleRate, base.features);
    FEATURE("VkPhysicalDeviceFeatures", inheritedQueries, base.features);
    if (api >= VK_API_VERSION_1_1 || has_extension(extensions, extension_count, "VK_KHR_16bit_storage")) {
        VkPhysicalDevice16BitStorageFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_16BIT_STORAGE_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevice16BitStorageFeatures", storageBuffer16BitAccess, values);
        FEATURE("VkPhysicalDevice16BitStorageFeatures", uniformAndStorageBuffer16BitAccess, values);
        FEATURE("VkPhysicalDevice16BitStorageFeatures", storagePushConstant16, values);
        FEATURE("VkPhysicalDevice16BitStorageFeatures", storageInputOutput16, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_4444_formats")) {
        VkPhysicalDevice4444FormatsFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_4444_FORMATS_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevice4444FormatsFeaturesEXT", formatA4R4G4B4, values);
        FEATURE("VkPhysicalDevice4444FormatsFeaturesEXT", formatA4B4G4R4, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_KHR_8bit_storage")) {
        VkPhysicalDevice8BitStorageFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_8BIT_STORAGE_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevice8BitStorageFeatures", storageBuffer8BitAccess, values);
        FEATURE("VkPhysicalDevice8BitStorageFeatures", uniformAndStorageBuffer8BitAccess, values);
        FEATURE("VkPhysicalDevice8BitStorageFeatures", storagePushConstant8, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_astc_decode_mode")) {
        VkPhysicalDeviceASTCDecodeFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ASTC_DECODE_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceASTCDecodeFeaturesEXT", decodeModeSharedExponent, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_acceleration_structure")) {
        VkPhysicalDeviceAccelerationStructureFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceAccelerationStructureFeaturesKHR", accelerationStructure, values);
        FEATURE("VkPhysicalDeviceAccelerationStructureFeaturesKHR", accelerationStructureCaptureReplay, values);
        FEATURE("VkPhysicalDeviceAccelerationStructureFeaturesKHR", accelerationStructureIndirectBuild, values);
        FEATURE("VkPhysicalDeviceAccelerationStructureFeaturesKHR", accelerationStructureHostCommands, values);
        FEATURE("VkPhysicalDeviceAccelerationStructureFeaturesKHR", descriptorBindingAccelerationStructureUpdateAfterBind, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_device_address_binding_report")) {
        VkPhysicalDeviceAddressBindingReportFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ADDRESS_BINDING_REPORT_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceAddressBindingReportFeaturesEXT", reportAddressBinding, values);
    }
    if (has_extension(extensions, extension_count, "VK_SEC_amigo_profiling")) {
        VkPhysicalDeviceAmigoProfilingFeaturesSEC values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_AMIGO_PROFILING_FEATURES_SEC};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceAmigoProfilingFeaturesSEC", amigoProfiling, values);
    }
    if (has_extension(extensions, extension_count, "VK_AMD_anti_lag")) {
        VkPhysicalDeviceAntiLagFeaturesAMD values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ANTI_LAG_FEATURES_AMD};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceAntiLagFeaturesAMD", antiLag, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_attachment_feedback_loop_dynamic_state")) {
        VkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT", attachmentFeedbackLoopDynamicState, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_attachment_feedback_loop_layout")) {
        VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT", attachmentFeedbackLoopLayout, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_blend_operation_advanced")) {
        VkPhysicalDeviceBlendOperationAdvancedFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BLEND_OPERATION_ADVANCED_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceBlendOperationAdvancedFeaturesEXT", advancedBlendCoherentOperations, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_border_color_swizzle")) {
        VkPhysicalDeviceBorderColorSwizzleFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BORDER_COLOR_SWIZZLE_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceBorderColorSwizzleFeaturesEXT", borderColorSwizzle, values);
        FEATURE("VkPhysicalDeviceBorderColorSwizzleFeaturesEXT", borderColorSwizzleFromImage, values);
    }
    if (has_extension(extensions, extension_count, "VK_VALVE_buffer_device_address_allocation_alignment")) {
        VkPhysicalDeviceBufferDeviceAddressAllocationAlignmentFeaturesVALVE values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_ALLOCATION_ALIGNMENT_FEATURES_VALVE};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceBufferDeviceAddressAllocationAlignmentFeaturesVALVE", bufferDeviceAddressAllocationAlignment, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_KHR_buffer_device_address")) {
        VkPhysicalDeviceBufferDeviceAddressFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceBufferDeviceAddressFeatures", bufferDeviceAddress, values);
        FEATURE("VkPhysicalDeviceBufferDeviceAddressFeatures", bufferDeviceAddressCaptureReplay, values);
        FEATURE("VkPhysicalDeviceBufferDeviceAddressFeatures", bufferDeviceAddressMultiDevice, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_buffer_device_address")) {
        VkPhysicalDeviceBufferDeviceAddressFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceBufferDeviceAddressFeaturesEXT", bufferDeviceAddress, values);
        FEATURE("VkPhysicalDeviceBufferDeviceAddressFeaturesEXT", bufferDeviceAddressCaptureReplay, values);
        FEATURE("VkPhysicalDeviceBufferDeviceAddressFeaturesEXT", bufferDeviceAddressMultiDevice, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_cluster_acceleration_structure")) {
        VkPhysicalDeviceClusterAccelerationStructureFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_ACCELERATION_STRUCTURE_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceClusterAccelerationStructureFeaturesNV", clusterAccelerationStructure, values);
    }
    if (has_extension(extensions, extension_count, "VK_HUAWEI_cluster_culling_shader")) {
        VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_CULLING_SHADER_FEATURES_HUAWEI};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI", clustercullingShader, values);
        FEATURE("VkPhysicalDeviceClusterCullingShaderFeaturesHUAWEI", multiviewClusterCullingShader, values);
    }
    if (has_extension(extensions, extension_count, "VK_AMD_device_coherent_memory")) {
        VkPhysicalDeviceCoherentMemoryFeaturesAMD values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COHERENT_MEMORY_FEATURES_AMD};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCoherentMemoryFeaturesAMD", deviceCoherentMemory, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_color_write_enable")) {
        VkPhysicalDeviceColorWriteEnableFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COLOR_WRITE_ENABLE_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceColorWriteEnableFeaturesEXT", colorWriteEnable, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_command_buffer_inheritance")) {
        VkPhysicalDeviceCommandBufferInheritanceFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMMAND_BUFFER_INHERITANCE_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCommandBufferInheritanceFeaturesNV", commandBufferInheritance, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_compute_occupancy_priority")) {
        VkPhysicalDeviceComputeOccupancyPriorityFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_OCCUPANCY_PRIORITY_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceComputeOccupancyPriorityFeaturesNV", computeOccupancyPriority, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_compute_shader_derivatives") || has_extension(extensions, extension_count, "VK_NV_compute_shader_derivatives")) {
        VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_SHADER_DERIVATIVES_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR", computeDerivativeGroupQuads, values);
        FEATURE("VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR", computeDerivativeGroupLinear, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_conditional_rendering")) {
        VkPhysicalDeviceConditionalRenderingFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceConditionalRenderingFeaturesEXT", conditionalRendering, values);
        FEATURE("VkPhysicalDeviceConditionalRenderingFeaturesEXT", inheritedConditionalRendering, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_cooperative_matrix2")) {
        VkPhysicalDeviceCooperativeMatrix2FeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_2_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCooperativeMatrix2FeaturesNV", cooperativeMatrixWorkgroupScope, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrix2FeaturesNV", cooperativeMatrixFlexibleDimensions, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrix2FeaturesNV", cooperativeMatrixReductions, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrix2FeaturesNV", cooperativeMatrixConversions, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrix2FeaturesNV", cooperativeMatrixPerElementOperations, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrix2FeaturesNV", cooperativeMatrixTensorAddressing, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrix2FeaturesNV", cooperativeMatrixBlockLoads, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_cooperative_matrix_conversion")) {
        VkPhysicalDeviceCooperativeMatrixConversionFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_CONVERSION_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCooperativeMatrixConversionFeaturesQCOM", cooperativeMatrixConversion, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_cooperative_matrix_decode_vector")) {
        VkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_DECODE_VECTOR_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV", cooperativeMatrixDecodeVector, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_cooperative_matrix")) {
        VkPhysicalDeviceCooperativeMatrixFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCooperativeMatrixFeaturesKHR", cooperativeMatrix, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrixFeaturesKHR", cooperativeMatrixRobustBufferAccess, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_cooperative_matrix")) {
        VkPhysicalDeviceCooperativeMatrixFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCooperativeMatrixFeaturesNV", cooperativeMatrix, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrixFeaturesNV", cooperativeMatrixRobustBufferAccess, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_cooperative_matrix_layouts")) {
        VkPhysicalDeviceCooperativeMatrixLayoutsFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_LAYOUTS_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCooperativeMatrixLayoutsFeaturesARM", cooperativeMatrixArmLayouts, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_cooperative_matrix_maintenance1")) {
        VkPhysicalDeviceCooperativeMatrixMaintenance1FeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_MAINTENANCE_1_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCooperativeMatrixMaintenance1FeaturesEXT", cooperativeMatrixProperties2, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrixMaintenance1FeaturesEXT", cooperativeMatrixReductions, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrixMaintenance1FeaturesEXT", cooperativeMatrixConversions, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrixMaintenance1FeaturesEXT", cooperativeMatrixPerElementOperations, values);
        FEATURE("VkPhysicalDeviceCooperativeMatrixMaintenance1FeaturesEXT", cooperativeMatrixGetCoordinate, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_cooperative_vector")) {
        VkPhysicalDeviceCooperativeVectorFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_VECTOR_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCooperativeVectorFeaturesNV", cooperativeVector, values);
        FEATURE("VkPhysicalDeviceCooperativeVectorFeaturesNV", cooperativeVectorTraining, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_copy_memory_indirect")) {
        VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR", indirectMemoryCopy, values);
        FEATURE("VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR", indirectMemoryToImageCopy, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_copy_memory_indirect")) {
        VkPhysicalDeviceCopyMemoryIndirectFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCopyMemoryIndirectFeaturesNV", indirectCopy, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_corner_sampled_image")) {
        VkPhysicalDeviceCornerSampledImageFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CORNER_SAMPLED_IMAGE_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCornerSampledImageFeaturesNV", cornerSampledImage, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_coverage_reduction_mode")) {
        VkPhysicalDeviceCoverageReductionModeFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COVERAGE_REDUCTION_MODE_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCoverageReductionModeFeaturesNV", coverageReductionMode, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_filter_cubic_clamp")) {
        VkPhysicalDeviceCubicClampFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUBIC_CLAMP_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCubicClampFeaturesQCOM", cubicRangeClamp, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_filter_cubic_weights")) {
        VkPhysicalDeviceCubicWeightsFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUBIC_WEIGHTS_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCubicWeightsFeaturesQCOM", selectableCubicWeights, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_custom_border_color")) {
        VkPhysicalDeviceCustomBorderColorFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_BORDER_COLOR_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCustomBorderColorFeaturesEXT", customBorderColors, values);
        FEATURE("VkPhysicalDeviceCustomBorderColorFeaturesEXT", customBorderColorWithoutFormat, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_custom_resolve")) {
        VkPhysicalDeviceCustomResolveFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_RESOLVE_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceCustomResolveFeaturesEXT", customResolve, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_data_graph")) {
        VkPhysicalDeviceDataGraphFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDataGraphFeaturesARM", dataGraph, values);
        FEATURE("VkPhysicalDeviceDataGraphFeaturesARM", dataGraphUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceDataGraphFeaturesARM", dataGraphSpecializationConstants, values);
        FEATURE("VkPhysicalDeviceDataGraphFeaturesARM", dataGraphDescriptorBuffer, values);
        FEATURE("VkPhysicalDeviceDataGraphFeaturesARM", dataGraphShaderModule, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_data_graph_model")) {
        VkPhysicalDeviceDataGraphModelFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_MODEL_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDataGraphModelFeaturesQCOM", dataGraphModel, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_data_graph_neural_accelerator_statistics")) {
        VkPhysicalDeviceDataGraphNeuralAcceleratorStatisticsFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_NEURAL_ACCELERATOR_STATISTICS_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDataGraphNeuralAcceleratorStatisticsFeaturesARM", dataGraphNeuralAcceleratorStatistics, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_data_graph_optical_flow")) {
        VkPhysicalDeviceDataGraphOpticalFlowFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DATA_GRAPH_OPTICAL_FLOW_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDataGraphOpticalFlowFeaturesARM", dataGraphOpticalFlow, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_dedicated_allocation_image_aliasing")) {
        VkPhysicalDeviceDedicatedAllocationImageAliasingFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEDICATED_ALLOCATION_IMAGE_ALIASING_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDedicatedAllocationImageAliasingFeaturesNV", dedicatedAllocationImageAliasing, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_depth_bias_control")) {
        VkPhysicalDeviceDepthBiasControlFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_BIAS_CONTROL_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDepthBiasControlFeaturesEXT", depthBiasControl, values);
        FEATURE("VkPhysicalDeviceDepthBiasControlFeaturesEXT", leastRepresentableValueForceUnormRepresentation, values);
        FEATURE("VkPhysicalDeviceDepthBiasControlFeaturesEXT", floatRepresentation, values);
        FEATURE("VkPhysicalDeviceDepthBiasControlFeaturesEXT", depthBiasExact, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_depth_clamp_control")) {
        VkPhysicalDeviceDepthClampControlFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_CONTROL_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDepthClampControlFeaturesEXT", depthClampControl, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_depth_clamp_zero_one") || has_extension(extensions, extension_count, "VK_KHR_depth_clamp_zero_one")) {
        VkPhysicalDeviceDepthClampZeroOneFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_ZERO_ONE_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDepthClampZeroOneFeaturesKHR", depthClampZeroOne, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_depth_clip_control")) {
        VkPhysicalDeviceDepthClipControlFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_CONTROL_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDepthClipControlFeaturesEXT", depthClipControl, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_depth_clip_enable")) {
        VkPhysicalDeviceDepthClipEnableFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_ENABLE_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDepthClipEnableFeaturesEXT", depthClipEnable, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_descriptor_buffer")) {
        VkPhysicalDeviceDescriptorBufferFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDescriptorBufferFeaturesEXT", descriptorBuffer, values);
        FEATURE("VkPhysicalDeviceDescriptorBufferFeaturesEXT", descriptorBufferCaptureReplay, values);
        FEATURE("VkPhysicalDeviceDescriptorBufferFeaturesEXT", descriptorBufferImageLayoutIgnored, values);
        FEATURE("VkPhysicalDeviceDescriptorBufferFeaturesEXT", descriptorBufferPushDescriptors, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_tensors")) {
        VkPhysicalDeviceDescriptorBufferTensorFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_TENSOR_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDescriptorBufferTensorFeaturesARM", descriptorBufferTensorDescriptors, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_descriptor_heap")) {
        VkPhysicalDeviceDescriptorHeapFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDescriptorHeapFeaturesEXT", descriptorHeap, values);
        FEATURE("VkPhysicalDeviceDescriptorHeapFeaturesEXT", descriptorHeapCaptureReplay, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_EXT_descriptor_indexing")) {
        VkPhysicalDeviceDescriptorIndexingFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", shaderInputAttachmentArrayDynamicIndexing, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", shaderUniformTexelBufferArrayDynamicIndexing, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", shaderStorageTexelBufferArrayDynamicIndexing, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", shaderUniformBufferArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", shaderSampledImageArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", shaderStorageBufferArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", shaderStorageImageArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", shaderInputAttachmentArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", shaderUniformTexelBufferArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", shaderStorageTexelBufferArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", descriptorBindingUniformBufferUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", descriptorBindingSampledImageUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", descriptorBindingStorageImageUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", descriptorBindingStorageBufferUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", descriptorBindingUniformTexelBufferUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", descriptorBindingStorageTexelBufferUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", descriptorBindingUpdateUnusedWhilePending, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", descriptorBindingPartiallyBound, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", descriptorBindingVariableDescriptorCount, values);
        FEATURE("VkPhysicalDeviceDescriptorIndexingFeatures", runtimeDescriptorArray, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_descriptor_pool_overallocation")) {
        VkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_POOL_OVERALLOCATION_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV", descriptorPoolOverallocation, values);
    }
    if (has_extension(extensions, extension_count, "VK_VALVE_descriptor_set_host_mapping")) {
        VkPhysicalDeviceDescriptorSetHostMappingFeaturesVALVE values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_SET_HOST_MAPPING_FEATURES_VALVE};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDescriptorSetHostMappingFeaturesVALVE", descriptorSetHostMapping, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_device_address_commands")) {
        VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_ADDRESS_COMMANDS_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR", deviceAddressCommands, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_device_generated_commands_compute")) {
        VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_COMPUTE_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV", deviceGeneratedCompute, values);
        FEATURE("VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV", deviceGeneratedComputePipelines, values);
        FEATURE("VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV", deviceGeneratedComputeCaptureReplay, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_device_generated_commands")) {
        VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT", deviceGeneratedCommands, values);
        FEATURE("VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT", dynamicGeneratedPipelineLayout, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_device_generated_commands")) {
        VkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV", deviceGeneratedCommands, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_device_memory_report")) {
        VkPhysicalDeviceDeviceMemoryReportFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_MEMORY_REPORT_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDeviceMemoryReportFeaturesEXT", deviceMemoryReport, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_device_diagnostics_config")) {
        VkPhysicalDeviceDiagnosticsConfigFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DIAGNOSTICS_CONFIG_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDiagnosticsConfigFeaturesNV", diagnosticsConfig, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_KHR_dynamic_rendering")) {
        VkPhysicalDeviceDynamicRenderingFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDynamicRenderingFeatures", dynamicRendering, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_KHR_dynamic_rendering_local_read")) {
        VkPhysicalDeviceDynamicRenderingLocalReadFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_LOCAL_READ_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDynamicRenderingLocalReadFeatures", dynamicRenderingLocalRead, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_dynamic_rendering_unused_attachments")) {
        VkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_UNUSED_ATTACHMENTS_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT", dynamicRenderingUnusedAttachments, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_elapsed_timer_query")) {
        VkPhysicalDeviceElapsedTimerQueryFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ELAPSED_TIMER_QUERY_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceElapsedTimerQueryFeaturesQCOM", elapsedTimerQuery, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_scissor_exclusive")) {
        VkPhysicalDeviceExclusiveScissorFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXCLUSIVE_SCISSOR_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceExclusiveScissorFeaturesNV", exclusiveScissor, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_extended_dynamic_state2")) {
        VkPhysicalDeviceExtendedDynamicState2FeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_2_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceExtendedDynamicState2FeaturesEXT", extendedDynamicState2, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState2FeaturesEXT", extendedDynamicState2LogicOp, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState2FeaturesEXT", extendedDynamicState2PatchControlPoints, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_extended_dynamic_state3")) {
        VkPhysicalDeviceExtendedDynamicState3FeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3TessellationDomainOrigin, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3DepthClampEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3PolygonMode, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3RasterizationSamples, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3SampleMask, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3AlphaToCoverageEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3AlphaToOneEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3LogicOpEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3ColorBlendEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3ColorBlendEquation, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3ColorWriteMask, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3RasterizationStream, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3ConservativeRasterizationMode, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3ExtraPrimitiveOverestimationSize, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3DepthClipEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3SampleLocationsEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3ColorBlendAdvanced, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3ProvokingVertexMode, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3LineRasterizationMode, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3LineStippleEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3DepthClipNegativeOneToOne, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3ViewportWScalingEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3ViewportSwizzle, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3CoverageToColorEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3CoverageToColorLocation, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3CoverageModulationMode, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3CoverageModulationTableEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3CoverageModulationTable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3CoverageReductionMode, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3RepresentativeFragmentTestEnable, values);
        FEATURE("VkPhysicalDeviceExtendedDynamicState3FeaturesEXT", extendedDynamicState3ShadingRateImageEnable, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_extended_dynamic_state")) {
        VkPhysicalDeviceExtendedDynamicStateFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceExtendedDynamicStateFeaturesEXT", extendedDynamicState, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_extended_flags")) {
        VkPhysicalDeviceExtendedFlagsFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_FLAGS_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceExtendedFlagsFeaturesKHR", extendedFlags, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_extended_sparse_address_space")) {
        VkPhysicalDeviceExtendedSparseAddressSpaceFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_SPARSE_ADDRESS_SPACE_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceExtendedSparseAddressSpaceFeaturesNV", extendedSparseAddressSpace, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_external_memory_rdma")) {
        VkPhysicalDeviceExternalMemoryRDMAFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_MEMORY_RDMA_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceExternalMemoryRDMAFeaturesNV", externalMemoryRDMA, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_device_fault")) {
        VkPhysicalDeviceFaultFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFaultFeaturesEXT", deviceFault, values);
        FEATURE("VkPhysicalDeviceFaultFeaturesEXT", deviceFaultVendorBinary, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_device_fault")) {
        VkPhysicalDeviceFaultFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFaultFeaturesKHR", deviceFault, values);
        FEATURE("VkPhysicalDeviceFaultFeaturesKHR", deviceFaultVendorBinary, values);
        FEATURE("VkPhysicalDeviceFaultFeaturesKHR", deviceFaultReportMasked, values);
        FEATURE("VkPhysicalDeviceFaultFeaturesKHR", deviceFaultDeviceLostOnMasked, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_format_pack")) {
        VkPhysicalDeviceFormatPackFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FORMAT_PACK_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFormatPackFeaturesARM", formatPack, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_fragment_density_map2")) {
        VkPhysicalDeviceFragmentDensityMap2FeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_2_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFragmentDensityMap2FeaturesEXT", fragmentDensityMapDeferred, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_fragment_density_map")) {
        VkPhysicalDeviceFragmentDensityMapFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFragmentDensityMapFeaturesEXT", fragmentDensityMap, values);
        FEATURE("VkPhysicalDeviceFragmentDensityMapFeaturesEXT", fragmentDensityMapDynamic, values);
        FEATURE("VkPhysicalDeviceFragmentDensityMapFeaturesEXT", fragmentDensityMapNonSubsampledImages, values);
    }
    if (has_extension(extensions, extension_count, "VK_VALVE_fragment_density_map_layered")) {
        VkPhysicalDeviceFragmentDensityMapLayeredFeaturesVALVE values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_LAYERED_FEATURES_VALVE};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFragmentDensityMapLayeredFeaturesVALVE", fragmentDensityMapLayered, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_fragment_density_map_offset") || has_extension(extensions, extension_count, "VK_QCOM_fragment_density_map_offset")) {
        VkPhysicalDeviceFragmentDensityMapOffsetFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_OFFSET_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFragmentDensityMapOffsetFeaturesEXT", fragmentDensityMapOffset, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_fragment_shader_barycentric") || has_extension(extensions, extension_count, "VK_NV_fragment_shader_barycentric")) {
        VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_BARYCENTRIC_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR", fragmentShaderBarycentric, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_fragment_shader_interlock")) {
        VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_INTERLOCK_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT", fragmentShaderSampleInterlock, values);
        FEATURE("VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT", fragmentShaderPixelInterlock, values);
        FEATURE("VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT", fragmentShaderShadingRateInterlock, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_fragment_shading_rate_enums")) {
        VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_ENUMS_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV", fragmentShadingRateEnums, values);
        FEATURE("VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV", supersampleFragmentShadingRates, values);
        FEATURE("VkPhysicalDeviceFragmentShadingRateEnumsFeaturesNV", noInvocationFragmentShadingRates, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_fragment_shading_rate")) {
        VkPhysicalDeviceFragmentShadingRateFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFragmentShadingRateFeaturesKHR", pipelineFragmentShadingRate, values);
        FEATURE("VkPhysicalDeviceFragmentShadingRateFeaturesKHR", primitiveFragmentShadingRate, values);
        FEATURE("VkPhysicalDeviceFragmentShadingRateFeaturesKHR", attachmentFragmentShadingRate, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_frame_boundary")) {
        VkPhysicalDeviceFrameBoundaryFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAME_BOUNDARY_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceFrameBoundaryFeaturesEXT", frameBoundary, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_EXT_global_priority_query") || has_extension(extensions, extension_count, "VK_KHR_global_priority")) {
        VkPhysicalDeviceGlobalPriorityQueryFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GLOBAL_PRIORITY_QUERY_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceGlobalPriorityQueryFeatures", globalPriorityQuery, values);
    }
    if (has_extension(extensions, extension_count, "VK_AMD_gpa_interface")) {
        VkPhysicalDeviceGpaFeaturesAMD values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GPA_FEATURES_AMD};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceGpaFeaturesAMD", perfCounters, values);
        FEATURE("VkPhysicalDeviceGpaFeaturesAMD", streamingPerfCounters, values);
        FEATURE("VkPhysicalDeviceGpaFeaturesAMD", sqThreadTracing, values);
        FEATURE("VkPhysicalDeviceGpaFeaturesAMD", clockModes, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_graphics_pipeline_library")) {
        VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT", graphicsPipelineLibrary, values);
    }
    if (has_extension(extensions, extension_count, "VK_GOOGLE_hdr_smpte_st_209450_metadata")) {
        VkPhysicalDeviceHdrSmpteSt209450FeaturesGOOGLE values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HDR_SMPTE_ST_209450_FEATURES_GOOGLE};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceHdrSmpteSt209450FeaturesGOOGLE", hdrSmpteSt209450, values);
    }
    if (has_extension(extensions, extension_count, "VK_HUAWEI_hdr_vivid")) {
        VkPhysicalDeviceHdrVividFeaturesHUAWEI values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HDR_VIVID_FEATURES_HUAWEI};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceHdrVividFeaturesHUAWEI", hdrVivid, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_EXT_host_image_copy")) {
        VkPhysicalDeviceHostImageCopyFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HOST_IMAGE_COPY_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceHostImageCopyFeatures", hostImageCopy, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_EXT_host_query_reset")) {
        VkPhysicalDeviceHostQueryResetFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_HOST_QUERY_RESET_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceHostQueryResetFeatures", hostQueryReset, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_image_2d_view_of_3d")) {
        VkPhysicalDeviceImage2DViewOf3DFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_2D_VIEW_OF_3D_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImage2DViewOf3DFeaturesEXT", image2DViewOf3D, values);
        FEATURE("VkPhysicalDeviceImage2DViewOf3DFeaturesEXT", sampler2DViewOf3D, values);
    }
    if (has_extension(extensions, extension_count, "VK_MESA_image_alignment_control")) {
        VkPhysicalDeviceImageAlignmentControlFeaturesMESA values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_ALIGNMENT_CONTROL_FEATURES_MESA};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImageAlignmentControlFeaturesMESA", imageAlignmentControl, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_image_compression_control")) {
        VkPhysicalDeviceImageCompressionControlFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_COMPRESSION_CONTROL_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImageCompressionControlFeaturesEXT", imageCompressionControl, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_image_compression_control_swapchain")) {
        VkPhysicalDeviceImageCompressionControlSwapchainFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_COMPRESSION_CONTROL_SWAPCHAIN_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImageCompressionControlSwapchainFeaturesEXT", imageCompressionControlSwapchain, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_image_processing2")) {
        VkPhysicalDeviceImageProcessing2FeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_2_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImageProcessing2FeaturesQCOM", textureBlockMatch2, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_image_processing3")) {
        VkPhysicalDeviceImageProcessing3FeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_3_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImageProcessing3FeaturesQCOM", imageGatherLinear, values);
        FEATURE("VkPhysicalDeviceImageProcessing3FeaturesQCOM", imageGatherExtendedModes, values);
        FEATURE("VkPhysicalDeviceImageProcessing3FeaturesQCOM", blockMatchExtendedClampToEdge, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_image_processing")) {
        VkPhysicalDeviceImageProcessingFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImageProcessingFeaturesQCOM", textureSampleWeighted, values);
        FEATURE("VkPhysicalDeviceImageProcessingFeaturesQCOM", textureBoxFilter, values);
        FEATURE("VkPhysicalDeviceImageProcessingFeaturesQCOM", textureBlockMatch, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_EXT_image_robustness")) {
        VkPhysicalDeviceImageRobustnessFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_ROBUSTNESS_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImageRobustnessFeatures", robustImageAccess, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_image_sliced_view_of_3d")) {
        VkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_SLICED_VIEW_OF_3D_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT", imageSlicedViewOf3D, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_image_tiling_control")) {
        VkPhysicalDeviceImageTilingControlFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_TILING_CONTROL_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImageTilingControlFeaturesEXT", imageTilingControl, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_image_view_min_lod")) {
        VkPhysicalDeviceImageViewMinLodFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_VIEW_MIN_LOD_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImageViewMinLodFeaturesEXT", minLod, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_KHR_imageless_framebuffer")) {
        VkPhysicalDeviceImagelessFramebufferFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGELESS_FRAMEBUFFER_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceImagelessFramebufferFeatures", imagelessFramebuffer, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_EXT_index_type_uint8") || has_extension(extensions, extension_count, "VK_KHR_index_type_uint8")) {
        VkPhysicalDeviceIndexTypeUint8Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INDEX_TYPE_UINT8_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceIndexTypeUint8Features", indexTypeUint8, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_inherited_viewport_scissor")) {
        VkPhysicalDeviceInheritedViewportScissorFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INHERITED_VIEWPORT_SCISSOR_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceInheritedViewportScissorFeaturesNV", inheritedViewportScissor2D, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_EXT_inline_uniform_block")) {
        VkPhysicalDeviceInlineUniformBlockFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INLINE_UNIFORM_BLOCK_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceInlineUniformBlockFeatures", inlineUniformBlock, values);
        FEATURE("VkPhysicalDeviceInlineUniformBlockFeatures", descriptorBindingInlineUniformBlockUpdateAfterBind, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_internally_synchronized_queues")) {
        VkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INTERNALLY_SYNCHRONIZED_QUEUES_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR", internallySynchronizedQueues, values);
    }
    if (has_extension(extensions, extension_count, "VK_HUAWEI_invocation_mask")) {
        VkPhysicalDeviceInvocationMaskFeaturesHUAWEI values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INVOCATION_MASK_FEATURES_HUAWEI};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceInvocationMaskFeaturesHUAWEI", invocationMask, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_legacy_dithering")) {
        VkPhysicalDeviceLegacyDitheringFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LEGACY_DITHERING_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceLegacyDitheringFeaturesEXT", legacyDithering, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_legacy_vertex_attributes")) {
        VkPhysicalDeviceLegacyVertexAttributesFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LEGACY_VERTEX_ATTRIBUTES_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceLegacyVertexAttributesFeaturesEXT", legacyVertexAttributes, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_EXT_line_rasterization") || has_extension(extensions, extension_count, "VK_KHR_line_rasterization")) {
        VkPhysicalDeviceLineRasterizationFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceLineRasterizationFeatures", rectangularLines, values);
        FEATURE("VkPhysicalDeviceLineRasterizationFeatures", bresenhamLines, values);
        FEATURE("VkPhysicalDeviceLineRasterizationFeatures", smoothLines, values);
        FEATURE("VkPhysicalDeviceLineRasterizationFeatures", stippledRectangularLines, values);
        FEATURE("VkPhysicalDeviceLineRasterizationFeatures", stippledBresenhamLines, values);
        FEATURE("VkPhysicalDeviceLineRasterizationFeatures", stippledSmoothLines, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_linear_color_attachment")) {
        VkPhysicalDeviceLinearColorAttachmentFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINEAR_COLOR_ATTACHMENT_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceLinearColorAttachmentFeaturesNV", linearColorAttachment, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_maintenance10")) {
        VkPhysicalDeviceMaintenance10FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_10_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMaintenance10FeaturesKHR", maintenance10, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_maintenance11")) {
        VkPhysicalDeviceMaintenance11FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_11_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMaintenance11FeaturesKHR", maintenance11, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_maintenance12")) {
        VkPhysicalDeviceMaintenance12FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_12_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMaintenance12FeaturesKHR", maintenance12, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_KHR_maintenance4")) {
        VkPhysicalDeviceMaintenance4Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_4_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMaintenance4Features", maintenance4, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_KHR_maintenance5")) {
        VkPhysicalDeviceMaintenance5Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_5_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMaintenance5Features", maintenance5, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_KHR_maintenance6")) {
        VkPhysicalDeviceMaintenance6Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_6_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMaintenance6Features", maintenance6, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_maintenance7")) {
        VkPhysicalDeviceMaintenance7FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_7_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMaintenance7FeaturesKHR", maintenance7, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_maintenance8")) {
        VkPhysicalDeviceMaintenance8FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_8_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMaintenance8FeaturesKHR", maintenance8, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_maintenance9")) {
        VkPhysicalDeviceMaintenance9FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_9_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMaintenance9FeaturesKHR", maintenance9, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_map_memory_placed")) {
        VkPhysicalDeviceMapMemoryPlacedFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAP_MEMORY_PLACED_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMapMemoryPlacedFeaturesEXT", memoryMapPlaced, values);
        FEATURE("VkPhysicalDeviceMapMemoryPlacedFeaturesEXT", memoryMapRangePlaced, values);
        FEATURE("VkPhysicalDeviceMapMemoryPlacedFeaturesEXT", memoryUnmapReserve, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_memory_decompression") || has_extension(extensions, extension_count, "VK_NV_memory_decompression")) {
        VkPhysicalDeviceMemoryDecompressionFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_DECOMPRESSION_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMemoryDecompressionFeaturesEXT", memoryDecompression, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_memory_priority")) {
        VkPhysicalDeviceMemoryPriorityFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PRIORITY_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMemoryPriorityFeaturesEXT", memoryPriority, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_mesh_shader")) {
        VkPhysicalDeviceMeshShaderFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMeshShaderFeaturesEXT", taskShader, values);
        FEATURE("VkPhysicalDeviceMeshShaderFeaturesEXT", meshShader, values);
        FEATURE("VkPhysicalDeviceMeshShaderFeaturesEXT", multiviewMeshShader, values);
        FEATURE("VkPhysicalDeviceMeshShaderFeaturesEXT", primitiveFragmentShadingRateMeshShader, values);
        FEATURE("VkPhysicalDeviceMeshShaderFeaturesEXT", meshShaderQueries, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_mesh_shader")) {
        VkPhysicalDeviceMeshShaderFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMeshShaderFeaturesNV", taskShader, values);
        FEATURE("VkPhysicalDeviceMeshShaderFeaturesNV", meshShader, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_multi_draw")) {
        VkPhysicalDeviceMultiDrawFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTI_DRAW_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMultiDrawFeaturesEXT", multiDraw, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_multisampled_render_to_single_sampled")) {
        VkPhysicalDeviceMultisampledRenderToSingleSampledFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTISAMPLED_RENDER_TO_SINGLE_SAMPLED_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMultisampledRenderToSingleSampledFeaturesEXT", multisampledRenderToSingleSampled, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_multisampled_render_to_swapchain")) {
        VkPhysicalDeviceMultisampledRenderToSwapchainFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTISAMPLED_RENDER_TO_SWAPCHAIN_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMultisampledRenderToSwapchainFeaturesEXT", multisampledRenderToSwapchain, values);
    }
    if (api >= VK_API_VERSION_1_1 || has_extension(extensions, extension_count, "VK_KHR_multiview")) {
        VkPhysicalDeviceMultiviewFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMultiviewFeatures", multiview, values);
        FEATURE("VkPhysicalDeviceMultiviewFeatures", multiviewGeometryShader, values);
        FEATURE("VkPhysicalDeviceMultiviewFeatures", multiviewTessellationShader, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_multiview_per_view_render_areas")) {
        VkPhysicalDeviceMultiviewPerViewRenderAreasFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_PER_VIEW_RENDER_AREAS_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMultiviewPerViewRenderAreasFeaturesQCOM", multiviewPerViewRenderAreas, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_multiview_per_view_viewports")) {
        VkPhysicalDeviceMultiviewPerViewViewportsFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_PER_VIEW_VIEWPORTS_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMultiviewPerViewViewportsFeaturesQCOM", multiviewPerViewViewports, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_mutable_descriptor_type") || has_extension(extensions, extension_count, "VK_VALVE_mutable_descriptor_type")) {
        VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MUTABLE_DESCRIPTOR_TYPE_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT", mutableDescriptorType, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_nested_command_buffer")) {
        VkPhysicalDeviceNestedCommandBufferFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NESTED_COMMAND_BUFFER_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceNestedCommandBufferFeaturesEXT", nestedCommandBuffer, values);
        FEATURE("VkPhysicalDeviceNestedCommandBufferFeaturesEXT", nestedCommandBufferRendering, values);
        FEATURE("VkPhysicalDeviceNestedCommandBufferFeaturesEXT", nestedCommandBufferSimultaneousUse, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_non_seamless_cube_map")) {
        VkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NON_SEAMLESS_CUBE_MAP_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT", nonSeamlessCubeMap, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_opacity_micromap")) {
        VkPhysicalDeviceOpacityMicromapFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceOpacityMicromapFeaturesEXT", micromap, values);
        FEATURE("VkPhysicalDeviceOpacityMicromapFeaturesEXT", micromapCaptureReplay, values);
        FEATURE("VkPhysicalDeviceOpacityMicromapFeaturesEXT", micromapHostCommands, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_opacity_micromap")) {
        VkPhysicalDeviceOpacityMicromapFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceOpacityMicromapFeaturesKHR", micromap, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_optical_flow")) {
        VkPhysicalDeviceOpticalFlowFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPTICAL_FLOW_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceOpticalFlowFeaturesNV", opticalFlow, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_pageable_device_local_memory")) {
        VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PAGEABLE_DEVICE_LOCAL_MEMORY_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT", pageableDeviceLocalMemory, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_partitioned_acceleration_structure")) {
        VkPhysicalDevicePartitionedAccelerationStructureFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PARTITIONED_ACCELERATION_STRUCTURE_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePartitionedAccelerationStructureFeaturesNV", partitionedAccelerationStructure, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_per_stage_descriptor_set")) {
        VkPhysicalDevicePerStageDescriptorSetFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PER_STAGE_DESCRIPTOR_SET_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePerStageDescriptorSetFeaturesNV", perStageDescriptorSet, values);
        FEATURE("VkPhysicalDevicePerStageDescriptorSetFeaturesNV", dynamicPipelineLayout, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_performance_counters_by_region")) {
        VkPhysicalDevicePerformanceCountersByRegionFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PERFORMANCE_COUNTERS_BY_REGION_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePerformanceCountersByRegionFeaturesARM", performanceCountersByRegion, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_performance_query")) {
        VkPhysicalDevicePerformanceQueryFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PERFORMANCE_QUERY_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePerformanceQueryFeaturesKHR", performanceCounterQueryPools, values);
        FEATURE("VkPhysicalDevicePerformanceQueryFeaturesKHR", performanceCounterMultipleQueryPools, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_pipeline_binary")) {
        VkPhysicalDevicePipelineBinaryFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_BINARY_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePipelineBinaryFeaturesKHR", pipelineBinaries, values);
    }
    if (has_extension(extensions, extension_count, "VK_SEC_pipeline_cache_incremental_mode")) {
        VkPhysicalDevicePipelineCacheIncrementalModeFeaturesSEC values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_CACHE_INCREMENTAL_MODE_FEATURES_SEC};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePipelineCacheIncrementalModeFeaturesSEC", pipelineCacheIncrementalMode, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_EXT_pipeline_creation_cache_control")) {
        VkPhysicalDevicePipelineCreationCacheControlFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_CREATION_CACHE_CONTROL_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePipelineCreationCacheControlFeatures", pipelineCreationCacheControl, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_pipeline_executable_properties")) {
        VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_EXECUTABLE_PROPERTIES_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR", pipelineExecutableInfo, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_pipeline_library_group_handles") || has_extension(extensions, extension_count, "VK_KHR_pipeline_library_group_handles")) {
        VkPhysicalDevicePipelineLibraryGroupHandlesFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_LIBRARY_GROUP_HANDLES_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePipelineLibraryGroupHandlesFeaturesKHR", pipelineLibraryGroupHandles, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_pipeline_opacity_micromap")) {
        VkPhysicalDevicePipelineOpacityMicromapFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_OPACITY_MICROMAP_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePipelineOpacityMicromapFeaturesARM", pipelineOpacityMicromap, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_pipeline_properties")) {
        VkPhysicalDevicePipelinePropertiesFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_PROPERTIES_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePipelinePropertiesFeaturesEXT", pipelinePropertiesIdentifier, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_EXT_pipeline_protected_access")) {
        VkPhysicalDevicePipelineProtectedAccessFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_PROTECTED_ACCESS_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePipelineProtectedAccessFeatures", pipelineProtectedAccess, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_EXT_pipeline_robustness")) {
        VkPhysicalDevicePipelineRobustnessFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_ROBUSTNESS_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePipelineRobustnessFeatures", pipelineRobustness, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_present_barrier")) {
        VkPhysicalDevicePresentBarrierFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_BARRIER_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePresentBarrierFeaturesNV", presentBarrier, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_present_id2")) {
        VkPhysicalDevicePresentId2FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_2_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePresentId2FeaturesKHR", presentId2, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_present_id")) {
        VkPhysicalDevicePresentIdFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePresentIdFeaturesKHR", presentId, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_present_metering")) {
        VkPhysicalDevicePresentMeteringFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_METERING_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePresentMeteringFeaturesNV", presentMetering, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_present_mode_fifo_latest_ready") || has_extension(extensions, extension_count, "VK_KHR_present_mode_fifo_latest_ready")) {
        VkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_MODE_FIFO_LATEST_READY_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR", presentModeFifoLatestReady, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_present_timing")) {
        VkPhysicalDevicePresentTimingFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_TIMING_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePresentTimingFeaturesEXT", presentTiming, values);
        FEATURE("VkPhysicalDevicePresentTimingFeaturesEXT", presentAtAbsoluteTime, values);
        FEATURE("VkPhysicalDevicePresentTimingFeaturesEXT", presentAtRelativeTime, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_present_wait2")) {
        VkPhysicalDevicePresentWait2FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_2_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePresentWait2FeaturesKHR", presentWait2, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_present_wait")) {
        VkPhysicalDevicePresentWaitFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePresentWaitFeaturesKHR", presentWait, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_primitive_restart_index")) {
        VkPhysicalDevicePrimitiveRestartIndexFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_RESTART_INDEX_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePrimitiveRestartIndexFeaturesEXT", primitiveRestartIndex, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_primitive_topology_list_restart")) {
        VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_TOPOLOGY_LIST_RESTART_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT", primitiveTopologyListRestart, values);
        FEATURE("VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT", primitiveTopologyPatchListRestart, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_primitives_generated_query")) {
        VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVES_GENERATED_QUERY_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT", primitivesGeneratedQuery, values);
        FEATURE("VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT", primitivesGeneratedQueryWithRasterizerDiscard, values);
        FEATURE("VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT", primitivesGeneratedQueryWithNonZeroStreams, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_private_data_base_handle")) {
        VkPhysicalDevicePrivateDataBaseHandleFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIVATE_DATA_BASE_HANDLE_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePrivateDataBaseHandleFeaturesNV", privateDataBaseHandle, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_EXT_private_data")) {
        VkPhysicalDevicePrivateDataFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIVATE_DATA_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePrivateDataFeatures", privateData, values);
    }
    if (api >= VK_API_VERSION_1_1) {
        VkPhysicalDeviceProtectedMemoryFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROTECTED_MEMORY_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceProtectedMemoryFeatures", protectedMemory, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_provoking_vertex")) {
        VkPhysicalDeviceProvokingVertexFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROVOKING_VERTEX_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceProvokingVertexFeaturesEXT", provokingVertexLast, values);
        FEATURE("VkPhysicalDeviceProvokingVertexFeaturesEXT", transformFeedbackPreservesProvokingVertex, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_push_constant_bank")) {
        VkPhysicalDevicePushConstantBankFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_CONSTANT_BANK_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDevicePushConstantBankFeaturesNV", pushConstantBank, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_queue_perf_hint")) {
        VkPhysicalDeviceQueuePerfHintFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_QUEUE_PERF_HINT_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceQueuePerfHintFeaturesQCOM", queuePerfHint, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_rgba10x6_formats")) {
        VkPhysicalDeviceRGBA10X6FormatsFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RGBA10X6_FORMATS_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRGBA10X6FormatsFeaturesEXT", formatRgba10x6WithoutYCbCrSampler, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_rasterization_order_attachment_access") || has_extension(extensions, extension_count, "VK_EXT_rasterization_order_attachment_access")) {
        VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RASTERIZATION_ORDER_ATTACHMENT_ACCESS_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT", rasterizationOrderColorAttachmentAccess, values);
        FEATURE("VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT", rasterizationOrderDepthAttachmentAccess, values);
        FEATURE("VkPhysicalDeviceRasterizationOrderAttachmentAccessFeaturesEXT", rasterizationOrderStencilAttachmentAccess, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_raw_access_chains")) {
        VkPhysicalDeviceRawAccessChainsFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAW_ACCESS_CHAINS_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRawAccessChainsFeaturesNV", shaderRawAccessChains, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_ray_query")) {
        VkPhysicalDeviceRayQueryFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRayQueryFeaturesKHR", rayQuery, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_ray_tracing_invocation_reorder")) {
        VkPhysicalDeviceRayTracingInvocationReorderFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_INVOCATION_REORDER_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRayTracingInvocationReorderFeaturesEXT", rayTracingInvocationReorder, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_ray_tracing_invocation_reorder")) {
        VkPhysicalDeviceRayTracingInvocationReorderFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_INVOCATION_REORDER_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRayTracingInvocationReorderFeaturesNV", rayTracingInvocationReorder, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_ray_tracing_linear_swept_spheres")) {
        VkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_LINEAR_SWEPT_SPHERES_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV", spheres, values);
        FEATURE("VkPhysicalDeviceRayTracingLinearSweptSpheresFeaturesNV", linearSweptSpheres, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_ray_tracing_maintenance1")) {
        VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_MAINTENANCE_1_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR", rayTracingMaintenance1, values);
        FEATURE("VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR", rayTracingPipelineTraceRaysIndirect2, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_ray_tracing_motion_blur")) {
        VkPhysicalDeviceRayTracingMotionBlurFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_MOTION_BLUR_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRayTracingMotionBlurFeaturesNV", rayTracingMotionBlur, values);
        FEATURE("VkPhysicalDeviceRayTracingMotionBlurFeaturesNV", rayTracingMotionBlurPipelineTraceRaysIndirect, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_ray_tracing_pipeline")) {
        VkPhysicalDeviceRayTracingPipelineFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRayTracingPipelineFeaturesKHR", rayTracingPipeline, values);
        FEATURE("VkPhysicalDeviceRayTracingPipelineFeaturesKHR", rayTracingPipelineShaderGroupHandleCaptureReplay, values);
        FEATURE("VkPhysicalDeviceRayTracingPipelineFeaturesKHR", rayTracingPipelineShaderGroupHandleCaptureReplayMixed, values);
        FEATURE("VkPhysicalDeviceRayTracingPipelineFeaturesKHR", rayTracingPipelineTraceRaysIndirect, values);
        FEATURE("VkPhysicalDeviceRayTracingPipelineFeaturesKHR", rayTraversalPrimitiveCulling, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_ray_tracing_position_fetch")) {
        VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_POSITION_FETCH_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR", rayTracingPositionFetch, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_ray_tracing_validation")) {
        VkPhysicalDeviceRayTracingValidationFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_VALIDATION_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRayTracingValidationFeaturesNV", rayTracingValidation, values);
    }
    if (has_extension(extensions, extension_count, "VK_IMG_relaxed_line_rasterization")) {
        VkPhysicalDeviceRelaxedLineRasterizationFeaturesIMG values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RELAXED_LINE_RASTERIZATION_FEATURES_IMG};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRelaxedLineRasterizationFeaturesIMG", relaxedLineRasterization, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_render_pass_striped")) {
        VkPhysicalDeviceRenderPassStripedFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RENDER_PASS_STRIPED_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRenderPassStripedFeaturesARM", renderPassStriped, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_representative_fragment_test")) {
        VkPhysicalDeviceRepresentativeFragmentTestFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_REPRESENTATIVE_FRAGMENT_TEST_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRepresentativeFragmentTestFeaturesNV", representativeFragmentTest, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_robustness2") || has_extension(extensions, extension_count, "VK_KHR_robustness2")) {
        VkPhysicalDeviceRobustness2FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceRobustness2FeaturesKHR", robustBufferAccess2, values);
        FEATURE("VkPhysicalDeviceRobustness2FeaturesKHR", robustImageAccess2, values);
        FEATURE("VkPhysicalDeviceRobustness2FeaturesKHR", nullDescriptor, values);
    }
    if (api >= VK_API_VERSION_1_1 || has_extension(extensions, extension_count, "VK_KHR_sampler_ycbcr_conversion")) {
        VkPhysicalDeviceSamplerYcbcrConversionFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SAMPLER_YCBCR_CONVERSION_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceSamplerYcbcrConversionFeatures", samplerYcbcrConversion, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_EXT_scalar_block_layout")) {
        VkPhysicalDeviceScalarBlockLayoutFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SCALAR_BLOCK_LAYOUT_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceScalarBlockLayoutFeatures", scalarBlockLayout, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_scheduling_controls")) {
        VkPhysicalDeviceSchedulingControlsFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SCHEDULING_CONTROLS_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceSchedulingControlsFeaturesARM", schedulingControls, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_KHR_separate_depth_stencil_layouts")) {
        VkPhysicalDeviceSeparateDepthStencilLayoutsFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SEPARATE_DEPTH_STENCIL_LAYOUTS_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceSeparateDepthStencilLayoutsFeatures", separateDepthStencilLayouts, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_64bit_indexing")) {
        VkPhysicalDeviceShader64BitIndexingFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_64_BIT_INDEXING_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShader64BitIndexingFeaturesEXT", shader64BitIndexing, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_shader_abort")) {
        VkPhysicalDeviceShaderAbortFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ABORT_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderAbortFeaturesKHR", shaderAbort, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_shader_atomic_float16_vector")) {
        VkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT16_VECTOR_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV", shaderFloat16VectorAtomics, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_atomic_float2")) {
        VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_2_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", shaderBufferFloat16Atomics, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", shaderBufferFloat16AtomicAdd, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", shaderBufferFloat16AtomicMinMax, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", shaderBufferFloat32AtomicMinMax, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", shaderBufferFloat64AtomicMinMax, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", shaderSharedFloat16Atomics, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", shaderSharedFloat16AtomicAdd, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", shaderSharedFloat16AtomicMinMax, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", shaderSharedFloat32AtomicMinMax, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", shaderSharedFloat64AtomicMinMax, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", shaderImageFloat32AtomicMinMax, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT", sparseImageFloat32AtomicMinMax, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_atomic_float")) {
        VkPhysicalDeviceShaderAtomicFloatFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", shaderBufferFloat32Atomics, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", shaderBufferFloat32AtomicAdd, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", shaderBufferFloat64Atomics, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", shaderBufferFloat64AtomicAdd, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", shaderSharedFloat32Atomics, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", shaderSharedFloat32AtomicAdd, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", shaderSharedFloat64Atomics, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", shaderSharedFloat64AtomicAdd, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", shaderImageFloat32Atomics, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", shaderImageFloat32AtomicAdd, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", sparseImageFloat32Atomics, values);
        FEATURE("VkPhysicalDeviceShaderAtomicFloatFeaturesEXT", sparseImageFloat32AtomicAdd, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_KHR_shader_atomic_int64")) {
        VkPhysicalDeviceShaderAtomicInt64Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_INT64_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderAtomicInt64Features", shaderBufferInt64Atomics, values);
        FEATURE("VkPhysicalDeviceShaderAtomicInt64Features", shaderSharedInt64Atomics, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_shader_bfloat16")) {
        VkPhysicalDeviceShaderBfloat16FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_BFLOAT16_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderBfloat16FeaturesKHR", shaderBFloat16Type, values);
        FEATURE("VkPhysicalDeviceShaderBfloat16FeaturesKHR", shaderBFloat16DotProduct, values);
        FEATURE("VkPhysicalDeviceShaderBfloat16FeaturesKHR", shaderBFloat16CooperativeMatrix, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_shader_clock")) {
        VkPhysicalDeviceShaderClockFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CLOCK_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderClockFeaturesKHR", shaderSubgroupClock, values);
        FEATURE("VkPhysicalDeviceShaderClockFeaturesKHR", shaderDeviceClock, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_shader_constant_data")) {
        VkPhysicalDeviceShaderConstantDataFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CONSTANT_DATA_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderConstantDataFeaturesKHR", shaderConstantData, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_shader_core_builtins")) {
        VkPhysicalDeviceShaderCoreBuiltinsFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CORE_BUILTINS_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderCoreBuiltinsFeaturesARM", shaderCoreBuiltins, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_EXT_shader_demote_to_helper_invocation")) {
        VkPhysicalDeviceShaderDemoteToHelperInvocationFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_DEMOTE_TO_HELPER_INVOCATION_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderDemoteToHelperInvocationFeatures", shaderDemoteToHelperInvocation, values);
    }
    if (api >= VK_API_VERSION_1_1) {
        VkPhysicalDeviceShaderDrawParametersFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_DRAW_PARAMETERS_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderDrawParametersFeatures", shaderDrawParameters, values);
    }
    if (has_extension(extensions, extension_count, "VK_AMD_shader_early_and_late_fragment_tests")) {
        VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_EARLY_AND_LATE_FRAGMENT_TESTS_FEATURES_AMD};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD", shaderEarlyAndLateFragmentTests, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_KHR_shader_expect_assume")) {
        VkPhysicalDeviceShaderExpectAssumeFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_EXPECT_ASSUME_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderExpectAssumeFeatures", shaderExpectAssume, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_KHR_shader_float16_int8")) {
        VkPhysicalDeviceShaderFloat16Int8Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT16_INT8_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderFloat16Int8Features", shaderFloat16, values);
        FEATURE("VkPhysicalDeviceShaderFloat16Int8Features", shaderInt8, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_float8")) {
        VkPhysicalDeviceShaderFloat8FeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT8_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderFloat8FeaturesEXT", shaderFloat8, values);
        FEATURE("VkPhysicalDeviceShaderFloat8FeaturesEXT", shaderFloat8CooperativeMatrix, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_KHR_shader_float_controls2")) {
        VkPhysicalDeviceShaderFloatControls2Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT_CONTROLS_2_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderFloatControls2Features", shaderFloatControls2, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_shader_fma")) {
        VkPhysicalDeviceShaderFmaFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FMA_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderFmaFeaturesKHR", shaderFmaFloat16, values);
        FEATURE("VkPhysicalDeviceShaderFmaFeaturesKHR", shaderFmaFloat32, values);
        FEATURE("VkPhysicalDeviceShaderFmaFeaturesKHR", shaderFmaFloat64, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_image_atomic_int64")) {
        VkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_IMAGE_ATOMIC_INT64_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT", shaderImageInt64Atomics, values);
        FEATURE("VkPhysicalDeviceShaderImageAtomicInt64FeaturesEXT", sparseImageInt64Atomics, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_shader_image_footprint")) {
        VkPhysicalDeviceShaderImageFootprintFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_IMAGE_FOOTPRINT_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderImageFootprintFeaturesNV", imageFootprint, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_shader_instrumentation")) {
        VkPhysicalDeviceShaderInstrumentationFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INSTRUMENTATION_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderInstrumentationFeaturesARM", shaderInstrumentation, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_KHR_shader_integer_dot_product")) {
        VkPhysicalDeviceShaderIntegerDotProductFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INTEGER_DOT_PRODUCT_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderIntegerDotProductFeatures", shaderIntegerDotProduct, values);
    }
    if (has_extension(extensions, extension_count, "VK_INTEL_shader_integer_functions2")) {
        VkPhysicalDeviceShaderIntegerFunctions2FeaturesINTEL values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_INTEGER_FUNCTIONS_2_FEATURES_INTEL};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderIntegerFunctions2FeaturesINTEL", shaderIntegerFunctions2, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_long_vector")) {
        VkPhysicalDeviceShaderLongVectorFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_LONG_VECTOR_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderLongVectorFeaturesEXT", longVector, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_shader_maximal_reconvergence")) {
        VkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MAXIMAL_RECONVERGENCE_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR", shaderMaximalReconvergence, values);
    }
    if (has_extension(extensions, extension_count, "VK_VALVE_shader_mixed_float_dot_product")) {
        VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MIXED_FLOAT_DOT_PRODUCT_FEATURES_VALVE};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE", shaderMixedFloatDotProductFloat16AccFloat32, values);
        FEATURE("VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE", shaderMixedFloatDotProductFloat16AccFloat16, values);
        FEATURE("VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE", shaderMixedFloatDotProductBFloat16Acc, values);
        FEATURE("VkPhysicalDeviceShaderMixedFloatDotProductFeaturesVALVE", shaderMixedFloatDotProductFloat8AccFloat32, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_module_identifier")) {
        VkPhysicalDeviceShaderModuleIdentifierFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MODULE_IDENTIFIER_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderModuleIdentifierFeaturesEXT", shaderModuleIdentifier, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_shader_multiple_wait_queues")) {
        VkPhysicalDeviceShaderMultipleWaitQueuesFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MULTIPLE_WAIT_QUEUES_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderMultipleWaitQueuesFeaturesQCOM", shaderMultipleWaitQueues, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_ocp_microscaling_types")) {
        VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OCP_MICROSCALING_TYPES_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT", shaderFloat4, values);
        FEATURE("VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT", shaderFloat6, values);
        FEATURE("VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT", shaderFloat8UnsignedE8M0, values);
        FEATURE("VkPhysicalDeviceShaderOCPMicroscalingTypesFeaturesEXT", shaderMXInt8, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_object")) {
        VkPhysicalDeviceShaderObjectFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderObjectFeaturesEXT", shaderObject, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_shader_quad_control")) {
        VkPhysicalDeviceShaderQuadControlFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_QUAD_CONTROL_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderQuadControlFeaturesKHR", shaderQuadControl, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_shader_relaxed_extended_instruction")) {
        VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_RELAXED_EXTENDED_INSTRUCTION_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR", shaderRelaxedExtendedInstruction, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_replicated_composites")) {
        VkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_REPLICATED_COMPOSITES_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT", shaderReplicatedComposites, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_shader_sm_builtins")) {
        VkPhysicalDeviceShaderSMBuiltinsFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SM_BUILTINS_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderSMBuiltinsFeaturesNV", shaderSMBuiltins, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_split_barrier")) {
        VkPhysicalDeviceShaderSplitBarrierFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SPLIT_BARRIER_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderSplitBarrierFeaturesEXT", shaderSplitBarrier, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_KHR_shader_subgroup_extended_types")) {
        VkPhysicalDeviceShaderSubgroupExtendedTypesFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_EXTENDED_TYPES_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderSubgroupExtendedTypesFeatures", shaderSubgroupExtendedTypes, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_subgroup_partitioned")) {
        VkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_PARTITIONED_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT", shaderSubgroupPartitioned, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_KHR_shader_subgroup_rotate")) {
        VkPhysicalDeviceShaderSubgroupRotateFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_ROTATE_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderSubgroupRotateFeatures", shaderSubgroupRotate, values);
        FEATURE("VkPhysicalDeviceShaderSubgroupRotateFeatures", shaderSubgroupRotateClustered, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_shader_subgroup_uniform_control_flow")) {
        VkPhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_UNIFORM_CONTROL_FLOW_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR", shaderSubgroupUniformControlFlow, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_KHR_shader_terminate_invocation")) {
        VkPhysicalDeviceShaderTerminateInvocationFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_TERMINATE_INVOCATION_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderTerminateInvocationFeatures", shaderTerminateInvocation, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_tile_image")) {
        VkPhysicalDeviceShaderTileImageFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_TILE_IMAGE_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderTileImageFeaturesEXT", shaderTileImageColorReadAccess, values);
        FEATURE("VkPhysicalDeviceShaderTileImageFeaturesEXT", shaderTileImageDepthReadAccess, values);
        FEATURE("VkPhysicalDeviceShaderTileImageFeaturesEXT", shaderTileImageStencilReadAccess, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_shader_uniform_buffer_unsized_array")) {
        VkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNIFORM_BUFFER_UNSIZED_ARRAY_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT", shaderUniformBufferUnsizedArray, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_shader_untyped_pointers")) {
        VkPhysicalDeviceShaderUntypedPointersFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNTYPED_POINTERS_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShaderUntypedPointersFeaturesKHR", shaderUntypedPointers, values);
    }
    if (has_extension(extensions, extension_count, "VK_NV_shading_rate_image")) {
        VkPhysicalDeviceShadingRateImageFeaturesNV values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADING_RATE_IMAGE_FEATURES_NV};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceShadingRateImageFeaturesNV", shadingRateImage, values);
        FEATURE("VkPhysicalDeviceShadingRateImageFeaturesNV", shadingRateCoarseSampleOrder, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_EXT_subgroup_size_control")) {
        VkPhysicalDeviceSubgroupSizeControlFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_SIZE_CONTROL_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceSubgroupSizeControlFeatures", subgroupSizeControl, values);
        FEATURE("VkPhysicalDeviceSubgroupSizeControlFeatures", computeFullSubgroups, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_subpass_merge_feedback")) {
        VkPhysicalDeviceSubpassMergeFeedbackFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBPASS_MERGE_FEEDBACK_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceSubpassMergeFeedbackFeaturesEXT", subpassMergeFeedback, values);
    }
    if (has_extension(extensions, extension_count, "VK_HUAWEI_subpass_shading")) {
        VkPhysicalDeviceSubpassShadingFeaturesHUAWEI values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBPASS_SHADING_FEATURES_HUAWEI};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceSubpassShadingFeaturesHUAWEI", subpassShading, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_swapchain_maintenance1") || has_extension(extensions, extension_count, "VK_KHR_swapchain_maintenance1")) {
        VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR", swapchainMaintenance1, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_KHR_synchronization2")) {
        VkPhysicalDeviceSynchronization2Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceSynchronization2Features", synchronization2, values);
    }
    if (has_extension(extensions, extension_count, "VK_ARM_tensors")) {
        VkPhysicalDeviceTensorFeaturesARM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TENSOR_FEATURES_ARM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceTensorFeaturesARM", tensorNonPacked, values);
        FEATURE("VkPhysicalDeviceTensorFeaturesARM", shaderTensorAccess, values);
        FEATURE("VkPhysicalDeviceTensorFeaturesARM", shaderStorageTensorArrayDynamicIndexing, values);
        FEATURE("VkPhysicalDeviceTensorFeaturesARM", shaderStorageTensorArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceTensorFeaturesARM", descriptorBindingStorageTensorUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceTensorFeaturesARM", tensors, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_texel_buffer_alignment")) {
        VkPhysicalDeviceTexelBufferAlignmentFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TEXEL_BUFFER_ALIGNMENT_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceTexelBufferAlignmentFeaturesEXT", texelBufferAlignment, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_texture_compression_astc_3d")) {
        VkPhysicalDeviceTextureCompressionASTC3DFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TEXTURE_COMPRESSION_ASTC_3D_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceTextureCompressionASTC3DFeaturesEXT", textureCompressionASTC_3D, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_EXT_texture_compression_astc_hdr")) {
        VkPhysicalDeviceTextureCompressionASTCHDRFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TEXTURE_COMPRESSION_ASTC_HDR_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceTextureCompressionASTCHDRFeatures", textureCompressionASTC_HDR, values);
    }
    if (has_extension(extensions, extension_count, "VK_SEC_throttle_hint")) {
        VkPhysicalDeviceThrottleHintFeaturesSEC values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_THROTTLE_HINT_FEATURES_SEC};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceThrottleHintFeaturesSEC", throttleHint, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_tile_memory_heap")) {
        VkPhysicalDeviceTileMemoryHeapFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_MEMORY_HEAP_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceTileMemoryHeapFeaturesQCOM", tileMemoryHeap, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_tile_properties")) {
        VkPhysicalDeviceTilePropertiesFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_PROPERTIES_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceTilePropertiesFeaturesQCOM", tileProperties, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_tile_shading")) {
        VkPhysicalDeviceTileShadingFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_SHADING_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShading, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingFragmentStage, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingColorAttachments, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingDepthAttachments, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingStencilAttachments, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingInputAttachments, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingSampledAttachments, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingPerTileDraw, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingPerTileDispatch, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingDispatchTile, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingApron, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingAnisotropicApron, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingAtomicOps, values);
        FEATURE("VkPhysicalDeviceTileShadingFeaturesQCOM", tileShadingImageProcessing, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_KHR_timeline_semaphore")) {
        VkPhysicalDeviceTimelineSemaphoreFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TIMELINE_SEMAPHORE_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceTimelineSemaphoreFeatures", timelineSemaphore, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_transform_feedback")) {
        VkPhysicalDeviceTransformFeedbackFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceTransformFeedbackFeaturesEXT", transformFeedback, values);
        FEATURE("VkPhysicalDeviceTransformFeedbackFeaturesEXT", geometryStreams, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_unified_image_layouts")) {
        VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFIED_IMAGE_LAYOUTS_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR", unifiedImageLayouts, values);
        FEATURE("VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR", unifiedImageLayoutsVideo, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_KHR_uniform_buffer_standard_layout")) {
        VkPhysicalDeviceUniformBufferStandardLayoutFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFORM_BUFFER_STANDARD_LAYOUT_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceUniformBufferStandardLayoutFeatures", uniformBufferStandardLayout, values);
    }
    if (api >= VK_API_VERSION_1_1 || has_extension(extensions, extension_count, "VK_KHR_variable_pointers")) {
        VkPhysicalDeviceVariablePointersFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VARIABLE_POINTERS_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVariablePointersFeatures", variablePointersStorageBuffer, values);
        FEATURE("VkPhysicalDeviceVariablePointersFeatures", variablePointers, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_vertex_address_binding_unrestricted")) {
        VkPhysicalDeviceVertexAddressBindingUnrestrictedFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ADDRESS_BINDING_UNRESTRICTED_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVertexAddressBindingUnrestrictedFeaturesEXT", vertexAddressBindingUnrestricted, values);
    }
    if (api >= VK_API_VERSION_1_4 || has_extension(extensions, extension_count, "VK_EXT_vertex_attribute_divisor") || has_extension(extensions, extension_count, "VK_KHR_vertex_attribute_divisor")) {
        VkPhysicalDeviceVertexAttributeDivisorFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_DIVISOR_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVertexAttributeDivisorFeatures", vertexAttributeInstanceRateDivisor, values);
        FEATURE("VkPhysicalDeviceVertexAttributeDivisorFeatures", vertexAttributeInstanceRateZeroDivisor, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_vertex_attribute_robustness")) {
        VkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_ROBUSTNESS_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT", vertexAttributeRobustness, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_vertex_input_dynamic_state")) {
        VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_INPUT_DYNAMIC_STATE_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT", vertexInputDynamicState, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_video_decode_vp9")) {
        VkPhysicalDeviceVideoDecodeVP9FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_DECODE_VP9_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVideoDecodeVP9FeaturesKHR", videoDecodeVP9, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_video_encode_av1")) {
        VkPhysicalDeviceVideoEncodeAV1FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_AV1_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVideoEncodeAV1FeaturesKHR", videoEncodeAV1, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_video_encode_feedback2")) {
        VkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_FEEDBACK_2_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR", videoEncodeFeedback2, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_video_encode_intra_refresh")) {
        VkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_INTRA_REFRESH_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR", videoEncodeIntraRefresh, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_video_encode_quantization_map")) {
        VkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_QUANTIZATION_MAP_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR", videoEncodeQuantizationMap, values);
    }
    if (has_extension(extensions, extension_count, "VK_VALVE_video_encode_rgb_conversion")) {
        VkPhysicalDeviceVideoEncodeRgbConversionFeaturesVALVE values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_RGB_CONVERSION_FEATURES_VALVE};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVideoEncodeRgbConversionFeaturesVALVE", videoEncodeRgbConversion, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_video_maintenance1")) {
        VkPhysicalDeviceVideoMaintenance1FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_1_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVideoMaintenance1FeaturesKHR", videoMaintenance1, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_video_maintenance2")) {
        VkPhysicalDeviceVideoMaintenance2FeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_2_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVideoMaintenance2FeaturesKHR", videoMaintenance2, values);
    }
    if (api >= VK_API_VERSION_1_2) {
        VkPhysicalDeviceVulkan11Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVulkan11Features", storageBuffer16BitAccess, values);
        FEATURE("VkPhysicalDeviceVulkan11Features", uniformAndStorageBuffer16BitAccess, values);
        FEATURE("VkPhysicalDeviceVulkan11Features", storagePushConstant16, values);
        FEATURE("VkPhysicalDeviceVulkan11Features", storageInputOutput16, values);
        FEATURE("VkPhysicalDeviceVulkan11Features", multiview, values);
        FEATURE("VkPhysicalDeviceVulkan11Features", multiviewGeometryShader, values);
        FEATURE("VkPhysicalDeviceVulkan11Features", multiviewTessellationShader, values);
        FEATURE("VkPhysicalDeviceVulkan11Features", variablePointersStorageBuffer, values);
        FEATURE("VkPhysicalDeviceVulkan11Features", variablePointers, values);
        FEATURE("VkPhysicalDeviceVulkan11Features", protectedMemory, values);
        FEATURE("VkPhysicalDeviceVulkan11Features", samplerYcbcrConversion, values);
        FEATURE("VkPhysicalDeviceVulkan11Features", shaderDrawParameters, values);
    }
    if (api >= VK_API_VERSION_1_2) {
        VkPhysicalDeviceVulkan12Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVulkan12Features", samplerMirrorClampToEdge, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", drawIndirectCount, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", storageBuffer8BitAccess, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", uniformAndStorageBuffer8BitAccess, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", storagePushConstant8, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderBufferInt64Atomics, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderSharedInt64Atomics, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderFloat16, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderInt8, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", descriptorIndexing, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderInputAttachmentArrayDynamicIndexing, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderUniformTexelBufferArrayDynamicIndexing, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderStorageTexelBufferArrayDynamicIndexing, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderUniformBufferArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderSampledImageArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderStorageBufferArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderStorageImageArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderInputAttachmentArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderUniformTexelBufferArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderStorageTexelBufferArrayNonUniformIndexing, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", descriptorBindingUniformBufferUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", descriptorBindingSampledImageUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", descriptorBindingStorageImageUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", descriptorBindingStorageBufferUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", descriptorBindingUniformTexelBufferUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", descriptorBindingStorageTexelBufferUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", descriptorBindingUpdateUnusedWhilePending, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", descriptorBindingPartiallyBound, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", descriptorBindingVariableDescriptorCount, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", runtimeDescriptorArray, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", samplerFilterMinmax, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", scalarBlockLayout, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", imagelessFramebuffer, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", uniformBufferStandardLayout, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderSubgroupExtendedTypes, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", separateDepthStencilLayouts, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", hostQueryReset, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", timelineSemaphore, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", bufferDeviceAddress, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", bufferDeviceAddressCaptureReplay, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", bufferDeviceAddressMultiDevice, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", vulkanMemoryModel, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", vulkanMemoryModelDeviceScope, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", vulkanMemoryModelAvailabilityVisibilityChains, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderOutputViewportIndex, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", shaderOutputLayer, values);
        FEATURE("VkPhysicalDeviceVulkan12Features", subgroupBroadcastDynamicId, values);
    }
    if (api >= VK_API_VERSION_1_3) {
        VkPhysicalDeviceVulkan13Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVulkan13Features", robustImageAccess, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", inlineUniformBlock, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", descriptorBindingInlineUniformBlockUpdateAfterBind, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", pipelineCreationCacheControl, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", privateData, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", shaderDemoteToHelperInvocation, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", shaderTerminateInvocation, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", subgroupSizeControl, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", computeFullSubgroups, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", synchronization2, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", textureCompressionASTC_HDR, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", shaderZeroInitializeWorkgroupMemory, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", dynamicRendering, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", shaderIntegerDotProduct, values);
        FEATURE("VkPhysicalDeviceVulkan13Features", maintenance4, values);
    }
    if (api >= VK_API_VERSION_1_4) {
        VkPhysicalDeviceVulkan14Features values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVulkan14Features", globalPriorityQuery, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", shaderSubgroupRotate, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", shaderSubgroupRotateClustered, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", shaderFloatControls2, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", shaderExpectAssume, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", rectangularLines, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", bresenhamLines, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", smoothLines, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", stippledRectangularLines, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", stippledBresenhamLines, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", stippledSmoothLines, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", vertexAttributeInstanceRateDivisor, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", vertexAttributeInstanceRateZeroDivisor, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", indexTypeUint8, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", dynamicRenderingLocalRead, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", maintenance5, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", maintenance6, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", pipelineProtectedAccess, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", pipelineRobustness, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", hostImageCopy, values);
        FEATURE("VkPhysicalDeviceVulkan14Features", pushDescriptor, values);
    }
    if (api >= VK_API_VERSION_1_2 || has_extension(extensions, extension_count, "VK_KHR_vulkan_memory_model")) {
        VkPhysicalDeviceVulkanMemoryModelFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_MEMORY_MODEL_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceVulkanMemoryModelFeatures", vulkanMemoryModel, values);
        FEATURE("VkPhysicalDeviceVulkanMemoryModelFeatures", vulkanMemoryModelDeviceScope, values);
        FEATURE("VkPhysicalDeviceVulkanMemoryModelFeatures", vulkanMemoryModelAvailabilityVisibilityChains, values);
    }
    if (has_extension(extensions, extension_count, "VK_KHR_workgroup_memory_explicit_layout")) {
        VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_WORKGROUP_MEMORY_EXPLICIT_LAYOUT_FEATURES_KHR};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR", workgroupMemoryExplicitLayout, values);
        FEATURE("VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR", workgroupMemoryExplicitLayoutScalarBlockLayout, values);
        FEATURE("VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR", workgroupMemoryExplicitLayout8BitAccess, values);
        FEATURE("VkPhysicalDeviceWorkgroupMemoryExplicitLayoutFeaturesKHR", workgroupMemoryExplicitLayout16BitAccess, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_ycbcr_2plane_444_formats")) {
        VkPhysicalDeviceYcbcr2Plane444FormatsFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_YCBCR_2_PLANE_444_FORMATS_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceYcbcr2Plane444FormatsFeaturesEXT", ycbcr2plane444Formats, values);
    }
    if (has_extension(extensions, extension_count, "VK_QCOM_ycbcr_degamma")) {
        VkPhysicalDeviceYcbcrDegammaFeaturesQCOM values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_YCBCR_DEGAMMA_FEATURES_QCOM};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceYcbcrDegammaFeaturesQCOM", ycbcrDegamma, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_ycbcr_image_arrays")) {
        VkPhysicalDeviceYcbcrImageArraysFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_YCBCR_IMAGE_ARRAYS_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceYcbcrImageArraysFeaturesEXT", ycbcrImageArrays, values);
    }
    if (has_extension(extensions, extension_count, "VK_EXT_zero_initialize_device_memory")) {
        VkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ZERO_INITIALIZE_DEVICE_MEMORY_FEATURES_EXT};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT", zeroInitializeDeviceMemory, values);
    }
    if (api >= VK_API_VERSION_1_3 || has_extension(extensions, extension_count, "VK_KHR_zero_initialize_workgroup_memory")) {
        VkPhysicalDeviceZeroInitializeWorkgroupMemoryFeatures values = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ZERO_INITIALIZE_WORKGROUP_MEMORY_FEATURES};
        base.pNext = &values;
        vkGetPhysicalDeviceFeatures2(physical, &base);
        FEATURE("VkPhysicalDeviceZeroInitializeWorkgroupMemoryFeatures", shaderZeroInitializeWorkgroupMemory, values);
    }
