#pragma once
#include "device.hpp"

#define GLM_FORCE_RADIANS
#define GLM_FROCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace engine
{
    class Model
    {
        public:
        struct Vertex
        {
            glm::vec2 position;

            static std::vector<VkVertexInputBindingDescription> GetBindingDescriptions();
            static std::vector<VkVertexInputAttributeDescription> GetAttributeDescriptions();
        };

        struct InstanceData
        {
            glm::vec2 position;
            float size;
            uint8_t color[4];
        };
        static_assert(sizeof(InstanceData) == 16, "InstanceData powinno mieć 16 bajtów");

        static constexpr size_t MAX_INSTANCES = 65536;

        Model(Device& device, const std::vector<Vertex> &vertices);
        ~Model();
        Model(const Model&) = delete;
        Model &operator=(const Model&) = delete;

        void SetFrameCount(size_t count);

        InstanceData* MapInstances(size_t frame);
        void SetInstanceCount(uint32_t count);

        void BindAndDraw(VkCommandBuffer commandBuffer, size_t frame);

        private:
        struct InstanceBuffer
        {
            VkBuffer buffer = VK_NULL_HANDLE;
            VkDeviceMemory memory = VK_NULL_HANDLE;
            void* mapped = nullptr;
        };

        void CreateVertexBuffers(const std::vector<Vertex> &vertices);
        void DestroyInstanceBuffers();

        Device& device;
        VkBuffer vertexBuffer;
        VkDeviceMemory vertexBufferMemory;
        uint32_t vertexCount = 0;

        std::vector<InstanceBuffer> instanceBuffers;
        uint32_t instanceCount = 0;
    };
}