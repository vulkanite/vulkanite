// SPDX-FileCopyrightText: Copyright (c) 2025-2026 Ingo Wald
// SPDX-License-Identifier: Apache-2.0
#include "vulkanite/DescriptorPool.h"

namespace vkn {

  DescriptorPool::DescriptorPool(LogicalDevice::SP const device,
                                 VkDescriptorType type)
    : device(device)
  {
    poolSize.type = type;
  }
  DescriptorPool::~DescriptorPool() { destroy(); }

  void DescriptorPool::create(int count)
  {
    destroy();
      
    poolSize.descriptorCount = count;//0;
      
    VkDescriptorPoolCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    createInfo.poolSizeCount = 1;
    createInfo.pPoolSizes = &poolSize;
    createInfo.maxSets = 1;
    createInfo.flags = /*need this?*/VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    VK_CALL(CreateDescriptorPool(device->handle,
                                 &createInfo, nullptr,
                                 &handle),
            "could not create descriptor pool");
  }

  void DescriptorPool::destroy()
  {
    if (handle == VK_NULL_HANDLE) return;
    vkDestroyDescriptorPool(device->handle, handle, nullptr);
    handle = VK_NULL_HANDLE;
  }
    
  DescriptorSetLayout::DescriptorSetLayout(LogicalDevice::SP const device)
    : device(device)
  {}
  
  void DescriptorSetLayout::create(const std::vector<VkDescriptorSetLayoutBinding> &bindings)
  {
    destroy();
    VkDescriptorSetLayoutCreateInfo createInfo = {
      VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    createInfo.pNext = nullptr;
    createInfo.flags = 0;
    createInfo.pBindings = bindings.data();
    createInfo.bindingCount = (int)bindings.size();
    VK_CALL(CreateDescriptorSetLayout
            (device->handle, &createInfo, nullptr, &handle),
            "could not create descriptor set layout");
    assert(handle);
  }
  
  void DescriptorSetLayout::destroy()
  {
    if (!handle) return;
      
    vkDestroyDescriptorSetLayout(device->handle,
                                 handle,
                                 nullptr);
    handle = VK_NULL_HANDLE;
  }

  DescriptorSetLayout::~DescriptorSetLayout() { destroy(); }
    
  DescriptorSet::DescriptorSet(LogicalDevice::SP const device)
    : device(device)
  {}
    
  DescriptorSet::~DescriptorSet()
  {
    free();
  }

  void DescriptorSet::free()
  {
    if (!handle) return;

    // PING; PRINT(poolHandle);
    // std::cout << "destroying descriptor set " << handle << std::endl;
    vkFreeDescriptorSets(device->handle,poolHandle,1,&handle);
    handle = 0;
  }
    
  void DescriptorSet::create(DescriptorPool &pool,
                             const DescriptorSetLayout &layout)
  {
    free();
      
    this->poolHandle = pool.handle;
    VkDescriptorSetAllocateInfo allocateInfo{};
    allocateInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocateInfo.descriptorPool = pool.handle;
    allocateInfo.pSetLayouts    = &layout.handle;
      
    allocateInfo.descriptorSetCount = 1;
    allocateInfo.pNext = nullptr;

    VK_CALL(AllocateDescriptorSets(device->handle,
                                   &allocateInfo,
                                   &handle),
            "could not allocate descriptor set");
    assert(handle);
  }

  DescriptorTable::DescriptorTable(LogicalDevice::SP const device,
                                   VkDescriptorType type)
    : pool(device,type),
      layout(device),
      descriptorSet(device),
      type(type)
  {}

  bool DescriptorTable::update(const std::vector<VkDescriptorImageInfo> &infos,
                               uint64_t version,
                               bool canResize)
  {
    const bool resize = canResize && infos.size() != size;
    if (this->version == version && !resize)
      return false;

    if (resize) {
      std::vector<VkDescriptorSetLayoutBinding> bindings = {
        {0, type, (uint32_t)infos.size(),
         VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR
         | VK_SHADER_STAGE_ANY_HIT_BIT_KHR
         | VK_SHADER_STAGE_INTERSECTION_BIT_KHR
         | VK_SHADER_STAGE_MISS_BIT_KHR
         | VK_SHADER_STAGE_COMPUTE_BIT
         | VK_SHADER_STAGE_RAYGEN_BIT_KHR,
         nullptr}
      };
      descriptorSet.free();
      layout.create(bindings);
      pool.create((int)infos.size());
      descriptorSet.create(pool,layout);
      size = infos.size();
    }
    this->version = version;

    const size_t numToWrite = std::min(size,infos.size());
    if (numToWrite == 0)
      return resize;

    VkWriteDescriptorSet write = {};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = descriptorSet.handle;
    write.dstBinding = 0;
    write.dstArrayElement = 0;
    write.descriptorType = type;
    write.descriptorCount = (uint32_t)numToWrite;
    write.pImageInfo = infos.data();
    vkUpdateDescriptorSets(descriptorSet.device->handle,1,&write,0,nullptr);
    return resize;
  }
    
} // ::vkn
