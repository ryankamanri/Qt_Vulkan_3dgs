#ifndef VULKAN_ITEM_H
#define VULKAN_ITEM_H

#pragma once
#include <QQuickItem>
#include <QSGRenderNode>
#include <QVulkanInstance>
#include <QVulkanFunctions>
#include <vulkan/vulkan.hpp>
#include <3dgs_cpp/include/3dgs/3dgs.h>

class VulkanRenderNode : public QSGRenderNode {
public:
    VulkanRenderNode(QQuickWindow *window);
    ~VulkanRenderNode();

    void render(const RenderState *) override;
    RenderingFlags flags() const override { return BoundedRectRendering; }
    QRectF rect() const override { return QRectF(0, 0, m_width, m_height); }

private:
    QQuickWindow *m_window;
    int m_width = 800, m_height = 600;

    // Vulkan 相关
    VkInstance m_instance = VK_NULL_HANDLE;
    VkDevice m_device = VK_NULL_HANDLE;
    VkQueue m_queue = VK_NULL_HANDLE;
    VkCommandBuffer m_cmdBuf = VK_NULL_HANDLE;
    // 这里你可以继续加 pipeline、buffers 等

    VulkanSplatting::RendererConfiguration vksplat_conf;
    std::unique_ptr<VulkanSplatting> vksplat_app;
};

class VulkanItem : public QQuickItem {
    Q_OBJECT
public:
    VulkanItem();

protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *) override;

private:
    QVulkanInstance inst; // 统一用这个vulkan instance
};


#endif // VULKAN_ITEM_H
