// a box of bytes the shaders read by place, rgba, no filter: a texture as any other, bound and let go of as one
static byte vulkan_create_image3(int3 size, vk_texture* texture) {
    const VkImageCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_3D,
        .format = VK_FORMAT_R8G8B8A8_UNORM,
        .extent = { size.x, size.y, size.z },
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    if (!vulkan_check(vkCreateImage(vk_device, &info, NULL, &texture->image), "vkCreateImage")) {
        return 0;
    }
    VkMemoryRequirements needs;
    vkGetImageMemoryRequirements(vk_device, texture->image, &needs);
    const VkMemoryAllocateInfo allocate = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = needs.size,
        .memoryTypeIndex = vulkan_memory_type(needs.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT),
    };
    if (!vulkan_check(vkAllocateMemory(vk_device, &allocate, NULL, &texture->memory), "vkAllocateMemory")) {
        return 0;
    }
    vkBindImageMemory(vk_device, texture->image, texture->memory, 0);
    const VkImageViewCreateInfo view = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .image = texture->image,
        .viewType = VK_IMAGE_VIEW_TYPE_3D,
        .format = VK_FORMAT_R8G8B8A8_UNORM,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 },
    };
    return vulkan_check(vkCreateImageView(vk_device, &view, NULL, &texture->view), "vkCreateImageView");
}

static inline guint zox_gpu_texture3_make(int3 size, const void* rgba) {
    const guint id = spawn_gpu_texture_buffer();
    vk_texture* texture = vk_texture_of(id);
    const VkDeviceSize bytes = (VkDeviceSize) size.x * size.y * size.z * 4;
    const vk_allocation staging = vulkan_slab_allocate(bytes, 0);
    if (!staging.handle || !vulkan_create_image3(size, texture)) {
        zox_gpu_dispose_texture(id);
        return 0;
    }
    texture->size = (int2) { size.x, size.y };
    memcpy(staging.mapped, rgba, bytes);
    const VkCommandBuffer commands = vulkan_upload_commands();
    vulkan_image_barrier(commands, texture->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    const VkBufferImageCopy copy = {
        .bufferOffset = staging.offset,
        .imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 },
        .imageExtent = { size.x, size.y, size.z },
    };
    vkCmdCopyBufferToImage(commands, staging.buffer, texture->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
    vulkan_image_barrier(commands, texture->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    texture->used = vk_serial_recording();
    vulkan_garbage_add((vk_garbage_item) { .allocation = staging.handle, .serial = vk_serial_recording() });
    return id;
}

static inline void zox_gpu_bind_texture3(guint id) {
    zox_gpu_bind_texture(id);
}

static inline void zox_gpu_dispose_texture3(guint id) {
    zox_gpu_dispose_texture(id);
}
