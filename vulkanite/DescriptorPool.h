// SPDX-FileCopyrightText: Copyright (c) 2025-2026 Ingo Wald
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "vulkanite/LogicalDevice.h"

namespace vkn {

  struct DescriptorPool {
    DescriptorPool(LogicalDevice::SP const device,
                   VkDescriptorType type);
    ~DescriptorPool();

    void create(int count);
    void destroy();
    
    VkDescriptorPool     handle      = VK_NULL_HANDLE;
    VkDescriptorPoolSize poolSize    = {};
    LogicalDevice::SP const device;
  };

  struct DescriptorSetLayout {
    DescriptorSetLayout(LogicalDevice::SP const device);
    void create(const std::vector<VkDescriptorSetLayoutBinding> &bindings);
    void destroy();
    ~DescriptorSetLayout();
    
    VkDescriptorSetLayout handle = VK_NULL_HANDLE;
    LogicalDevice::SP const device;
  };
  
  struct DescriptorSet {
    DescriptorSet(LogicalDevice::SP const device);
    ~DescriptorSet();
    
    void free();
    void create(DescriptorPool &pool,
                const DescriptorSetLayout &layout);
    
    VkDescriptorPool poolHandle = 0;
    VkDescriptorSet       handle = VK_NULL_HANDLE;
    LogicalDevice::SP const device;
  };

  /*! an array of samplers or images that gets bound to binding 0 of a
      given descriptor set; including the pool and layout for that
      set */
  struct DescriptorTable {
    DescriptorTable(LogicalDevice::SP const device,
                    VkDescriptorType type);

    /*! makes sure that descriptors match the given list, where
        'version' identifies the state of that list (so we can skip
        the update if nothing changed). If 'canResize' is true this may
        re-create the layout to fit the size of the list; in this case
        this returns true, and whatever pipeline (layout) was created
        with the old layout has to be re-created, too. */
    bool update(const std::vector<VkDescriptorImageInfo> &infos,
                uint64_t version,
                bool canResize);

    DescriptorPool         pool;
    DescriptorSetLayout    layout;
    DescriptorSet          descriptorSet;
    VkDescriptorType const type;
    size_t                 size = 0;
    uint64_t               version = 0;
  };
  
} // ::vkn
