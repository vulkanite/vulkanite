// SPDX-FileCopyrightText: Copyright (c) 2025-2026 Ingo Wald
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "vulkanite/ShaderProgram.h"
#include "vulkanite/DescriptorPool.h"

namespace vkn {

  struct Compute : public ShaderProgram {
    typedef std::shared_ptr<Compute> SP;
      
    Compute(ShaderModule *shaderModule,
            const std::string &entryPoint,
            const size_t size);
    virtual ~Compute();
      
    void launch(const glm::ivec3 numBlocks,
                const void *pArgs);
      
    /*! makes sure descriptors reflect the context's current samplers
        and images, and (re-)builds the pipeline if required */
    void update();
    void buildPipeline();
    void destroyPipeline();

    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    VkPipeline       pipeline = VK_NULL_HANDLE;
    const size_t size;

    /*! our own sampler and image descriptors, so compute kernels do
        not depend on the ray tracing pipeline having been built */
    DescriptorTable  samplers;
    DescriptorTable  image2Ds;
  };
    
}
