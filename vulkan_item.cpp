#include "vulkan_item.hpp"
#include <QQuickWindow>
#include <QDebug>
#include <3dgs_cpp/src/vulkan/windowing/QtQuickWindowWrapper.h>

std::shared_ptr<Window> VulkanSplatting::createQtQuickWindow(QQuickWindow* parent) {
    return std::make_shared<QtQuickWindowWrapper>(parent);
}

VulkanRenderNode::VulkanRenderNode(QQuickWindow *window)
    : m_window(window)
{
    // // 从 QQuickWindow 获取 Vulkan 设备和队列
    // QSGRendererInterface *rif = window->rendererInterface(); // it is an abstract graphic api backend interface
    // if (rif->graphicsApi() != QSGRendererInterface::Vulkan) {
    //     qFatal() << "Fatal: VulkanRenderNode need QSGRendererInterface::Vulkan as its backend.";
    // }
    // m_device = reinterpret_cast<VkDevice>(rif->getResource(window, QSGRendererInterface::DeviceResource));
    // m_queue  = reinterpret_cast<VkQueue>(rif->getResource(window, QSGRendererInterface::CommandQueueResource));

    // 这里可以初始化 Vulkan pipeline
    // qDebug() << "Vulkan device =" << m_device << "queue =" << m_queue;

    // 配置QQuickWindow & vulkan splatting
    vksplat_conf = VulkanSplatting::RendererConfiguration();
    vksplat_conf.window = VulkanSplatting::createQtQuickWindow(window);
    vksplat_app = std::make_unique<VulkanSplatting>(vksplat_conf);
    vksplat_app->initialize();



}

VulkanRenderNode::~VulkanRenderNode()
{
    // 清理 Vulkan 资源
}

int count = 0;

void VulkanRenderNode::render(const RenderState *)
{
    // 在这里提交 Vulkan 命令
    // 这里只做示例，实际要用 m_cmdBuf 录制 vkCmdDraw

    // qDebug() << "Rendering frame with Vulkan x " << ++count;
}

VulkanItem::VulkanItem()
{
    setFlag(ItemHasContents, true);
    // // create Qt vulkan instance
    // inst.setLayers({ "VK_LAYER_KHRONOS_validation" });
    // inst.create();
    // // 强制让 scene graph 使用该 vulkan instance
    // window()->setVulkanInstance(&inst);

    // connect(this, &QQuickItem::windowChanged, this, [this](QQuickWindow* win) {
    //     qDebug() << "window " << this->window() << " change to " << win;
    //     connect(win, &QQuickWindow::sceneGraphInitialized, this, [this]() {
    //         qDebug() << "Initialized scene graph";
    //         auto vksplat_conf = VulkanSplatting::RendererConfiguration();
    //         vksplat_conf.window = VulkanSplatting::createQtQuickWindow(this->window());
    //         auto vksplat_app = std::make_unique<VulkanSplatting>(vksplat_conf);
    //         vksplat_app->initialize();
    //     });
    // });

}


QSGNode *VulkanItem::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    qDebug() << "called updatePaintNode";

    VulkanRenderNode *node = static_cast<VulkanRenderNode *>(oldNode);
    if (!node)
        node = new VulkanRenderNode(window());
    return node;
}
