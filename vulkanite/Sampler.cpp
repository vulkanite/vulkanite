// SPDX-FileCopyrightText: Copyright (c) 2025-2026 Ingo Wald
// SPDX-License-Identifier: Apache-2.0
#include "vulkanite/Sampler.h"
#include "vulkanite/LogicalDevice.h"
#include "vulkanite/Context.h"

namespace vkn {

  VkSamplerAddressMode toVulkan(VKNSamplerAddressMode mode)
  {
    switch(mode) {
    case VKN_SAMPLER_WRAP:   return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    case VKN_SAMPLER_CLAMP:  return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    case VKN_SAMPLER_BORDER: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    case VKN_SAMPLER_MIRROR: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    default: assert(0);
    };
    assert(0);
    return VK_SAMPLER_ADDRESS_MODE_REPEAT;
  }
  
  VkFilter toVulkan(VKNSamplerFilterMode ours)
  {
    switch (ours) {
    case VKN_SAMPLER_NEAREST  : return VK_FILTER_NEAREST;
    case VK_FILTER_LINEAR     : return VK_FILTER_LINEAR;
    default: VK_FILTER_LINEAR : return VK_FILTER_LINEAR;
    }
  }

  /*! the one of vulkan's built-in border colors that is closest to the
      requested one; for devices that can't do arbitrary colors */
  VkBorderColor closestBuiltInBorderColor(const float *rgba)
  {
    if (rgba[3] < .5f)
      return VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    return (rgba[0]+rgba[1]+rgba[2] < 1.5f)
      ? VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK
      : VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
  }

  Sampler::Sampler(Context *context,
            Image::SP image,
            VKNSamplerFilterMode filterMode,
            VKNSamplerAddressMode addressMode_x,
            VKNSamplerAddressMode addressMode_y,
            const float *borderColorRGBA,
            bool unnormalizedCoords)
    : Object(context),
      image(image)
  {
    auto device = context->device;
    
    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = toVulkan(filterMode);
    samplerInfo.minFilter = toVulkan(filterMode);
    samplerInfo.addressModeU = toVulkan(addressMode_x);
    samplerInfo.addressModeV = toVulkan(addressMode_y);
    samplerInfo.addressModeW = toVulkan(addressMode_x);
    samplerInfo.anisotropyEnable = VK_FALSE;

    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    samplerInfo.mipLodBias = 0.0f;
    samplerInfo.minLod = 0.0f;
    // vulkan requires lod range to be 0 for unnormalized coords
    samplerInfo.maxLod = unnormalizedCoords ? 0.f : VK_LOD_CLAMP_NONE;
    samplerInfo.unnormalizedCoordinates
      = unnormalizedCoords ? VK_TRUE : VK_FALSE;
    samplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_BLACK;
    VkSamplerCustomBorderColorCreateInfoEXT customColorInfo{};
    const bool usesBorder
      =  addressMode_x == VKN_SAMPLER_BORDER
      || addressMode_y == VKN_SAMPLER_BORDER;
    if (borderColorRGBA && usesBorder) {
      if (device->canDoCustomBorderColors) {
        customColorInfo.sType
          = VK_STRUCTURE_TYPE_SAMPLER_CUSTOM_BORDER_COLOR_CREATE_INFO_EXT;
        memcpy(customColorInfo.customBorderColor.float32,borderColorRGBA,
               4*sizeof(float));
        customColorInfo.format = toVulkan(image->texelFormat);
        samplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_CUSTOM_EXT;
        samplerInfo.pNext = &customColorInfo;
      } else {
        std::cout << "#vkn: WARNING - device does not support custom border "
                  << "colors, using closest built-in one" << std::endl;
        samplerInfo.borderColor = closestBuiltInBorderColor(borderColorRGBA);
      }
    }
    VK_CALL(CreateSampler(device->handle, &samplerInfo,
                            nullptr, &this->handle),
            "could not create sampler");
    // last, so we don't get tracked if any of the above throws
    ID = context->rtPipeline.samplers.insert(this);
  }
  
  Sampler::~Sampler()
  {
    vkDestroySampler(device->handle,this->handle, nullptr);
    this->handle = VK_NULL_HANDLE;
    context->rtPipeline.samplers.remove(this->ID);
  }
  
}

