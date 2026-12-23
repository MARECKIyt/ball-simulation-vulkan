#include "model.hpp"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstring>

namespace engine
{
    Model::Model(Device& device, const std::vector<Vertex> &vertices) : device{device}
    {
        CreateVertexBuffers(vertices);
    }

    Model::~Model()
    {
        DestroyInstanceBuffers();
        vkDestroyBuffer(device.device(), vertexBuffer, nullptr);
        vkFreeMemory(device.device(), vertexBufferMemory, nullptr);
    }

    void Model::CreateVertexBuffers(const std::vector<Vertex> &vertices)
    {
        vertexCount = static_cast<uint32_t>(vertices.size());
        assert(vertexCount >= 3 && "muszą być conajmniej 3 wierzchołki");
        VkDeviceSize bufferSize = sizeof(vertices[0]) * vertexCount;
        device.createBuffer(bufferSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, vertexBuffer, vertexBufferMemory);

        void *data;
        vkMapMemory(device.device(), vertexBufferMemory, 0, bufferSize, 0, &data);
        memcpy(data, vertices.data(), static_cast<size_t>(bufferSize));
        vkUnmapMemory(device.device(), vertexBufferMemory);
    }

    std::vector<VkVertexInputBindingDescription> Model::Vertex::GetBindingDescriptions()
    {
        std::vector<VkVertexInputBindingDescription> bindings(2);

        bindings[0].binding = 0;
        bindings[0].stride = sizeof(Vertex);
        bindings[0].inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        bindings[1].binding = 1;
        bindings[1].stride = sizeof(InstanceData);
        bindings[1].inputRate = VK_VERTEX_INPUT_RATE_INSTANCE;

        return bindings;
    }

    std::vector<VkVertexInputAttributeDescription> Model::Vertex::GetAttributeDescriptions()
    {
        std::vector<VkVertexInputAttributeDescription> attrs(4);

        attrs[0].binding = 0;
        attrs[0].location = 0;
        attrs[0].format = VK_FORMAT_R32G32_SFLOAT;
        attrs[0].offset = offsetof(Vertex, position);

        attrs[1].binding = 1;
        attrs[1].location = 1;
        attrs[1].format = VK_FORMAT_R32G32_SFLOAT;
        attrs[1].offset = offsetof(InstanceData, position);

        attrs[2].binding = 1;
        attrs[2].location = 2;
        attrs[2].format = VK_FORMAT_R32G32_SFLOAT;
        attrs[2].offset = offsetof(InstanceData, size);

        attrs[3].binding = 1;
        attrs[3].location = 3;
        attrs[3].format = VK_FORMAT_R32G32B32_SFLOAT;
        attrs[3].offset = offsetof(InstanceData, color);

        return attrs;
    }

    void Model::DestroyInstanceBuffers()
    {
        for (InstanceBuffer& ib : instanceBuffers)
        {
            if (ib.mapped) vkUnmapMemory(device.device(), ib.memory);
            if (ib.buffer != VK_NULL_HANDLE) vkDestroyBuffer(device.device(), ib.buffer, nullptr);
            if (ib.memory != VK_NULL_HANDLE) vkFreeMemory(device.device(), ib.memory, nullptr);
        }
        instanceBuffers.clear();
    }

    void Model::SetFrameCount(size_t count)
    {
        if (count == instanceBuffers.size()) return;

        DestroyInstanceBuffers();
        instanceBuffers.resize(count);

        VkDeviceSize bufferSize = sizeof(InstanceData) * MAX_INSTANCES;
        for (InstanceBuffer& ib : instanceBuffers)
        {
            device.createBuffer(
                bufferSize,
                VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                ib.buffer,
                ib.memory
            );
            // mapujemy raz na stałe, pamięć jest HOST_COHERENT więc nie trzeba flushować
            vkMapMemory(device.device(), ib.memory, 0, bufferSize, 0, &ib.mapped);
        }
    }

    Model::InstanceData* Model::MapInstances(size_t frame)
    {
        assert(frame < instanceBuffers.size() && "najpierw wywołaj SetFrameCount");
        return static_cast<InstanceData*>(instanceBuffers[frame].mapped);
    }

    void Model::SetInstanceCount(uint32_t count)
    {
        instanceCount = std::min<uint32_t>(count, static_cast<uint32_t>(MAX_INSTANCES));
    }

    void Model::BindAndDraw(VkCommandBuffer commandBuffer, size_t frame)
    {
        assert(frame < instanceBuffers.size() && "najpierw wywołaj SetFrameCount");
        if (instanceCount == 0) return;

        VkBuffer buffers[] = {vertexBuffer, instanceBuffers[frame].buffer};
        VkDeviceSize offsets[] = {0, 0};
        vkCmdBindVertexBuffers(commandBuffer, 0, 2, buffers, offsets);
        vkCmdDraw(commandBuffer, vertexCount, instanceCount, 0, 0);
    }
}