#ifndef QTQUICKWWINDOW_H
#define QTQUICKWWINDOW_H

#include "../Window.h"
#include "../VulkanContext.h"
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QVulkanInstance>
#include <QVulkanFunctions>
#include <QPointer>
#include <memory>

class QtQuickWindowWrapper : public Window, private QObject {
public:
    explicit QtQuickWindowWrapper(QQuickWindow *w)
        : window(w) {
        if (!window) {
            qFatal() << "FATAL ERROR: QQuickWindow is null";
        }

        // 从 QQuickWindow 获取 Vulkan 设备和队列
        QSGRendererInterface *rif = window->rendererInterface(); // it is an abstract graphic api backend interface
        if (rif->graphicsApi() != QSGRendererInterface::Vulkan) {
            qFatal() << "Fatal: QtQuickWindow need QSGRendererInterface::Vulkan as its backend.";
        }

        // create native vulkan context
        m_context.instance = window->vulkanInstance()->vkInstance();
        // IMPORTANT NOTE: getResource will return the pointer to handle especially for Vulkan backend, see official docs for more infos.
        m_context.physicalDevice = *reinterpret_cast<VkPhysicalDevice*>(rif->getResource(window, QSGRendererInterface::PhysicalDeviceResource));
        m_context.device = *reinterpret_cast<VkDevice*>(rif->getResource(window, QSGRendererInterface::DeviceResource));
        m_context.queue = *reinterpret_cast<VkQueue*>(rif->getResource(window, QSGRendererInterface::CommandQueueResource));

        // load Vulkan instance & device functions.
        // Note that we can only load `vkGetInstanceProcAddr` & `vkGetDeviceProcAddr` from instance given by window.
        auto inst_load_func = reinterpret_cast<PFN_vkGetInstanceProcAddr>(window->vulkanInstance()->getInstanceProcAddr("vkGetInstanceProcAddr"));
        auto device_load_func = reinterpret_cast<PFN_vkGetDeviceProcAddr>(window->vulkanInstance()->getInstanceProcAddr("vkGetDeviceProcAddr"));

        // dispatch all functions to global variable vk::detail::defaultDispatchLoaderDynamic (when assigned VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1)
        VULKAN_HPP_DEFAULT_DISPATCHER.init(m_context.instance, inst_load_func, m_context.device, device_load_func);

        // so that you can call Vulkan functions in C++ style!

        qDebug() << "QtQuickWindowWrapper initialized.";
    }

    std::shared_ptr<VulkanContext> createVulkanContext() {
        auto context = std::make_shared<VulkanContext>();
        // TODO: fill with this VkContext.
    }

    VkSurfaceKHR createSurface(std::shared_ptr<VulkanContext> context) override {

        // Qt 会自动创建 VkSurfaceKHR，直接通过 QVulkanInstance 拿
        QVulkanInstance *inst = window->vulkanInstance();
        if (!inst) {
            qFatal() << "FATAL ERROR: QQuickWindow::vulkanInstance() is null";
            return VK_NULL_HANDLE;
        }

        VkSurfaceKHR surface = QVulkanInstance::surfaceForWindow(window);
        return surface;
    }

    std::vector<std::string> getRequiredInstanceExtensions() override {
        std::vector<std::string> extensions;
        if (QVulkanInstance *inst = window->vulkanInstance()) {
            auto lst = inst->extensions();
            for (const QByteArray &e : lst) {
                extensions.emplace_back(e.constData());
            }
        }
        return extensions;
    }

    [[nodiscard]] std::pair<uint32_t, uint32_t> getFramebufferSize() const override {
        if (!window) return {0, 0};
        return {static_cast<uint32_t>(window->width()),
                static_cast<uint32_t>(window->height())};
    }

    bool tick() override {
        if (!window) return false;
        // Qt 自己有事件循环，这里返回窗口是否可见即可
        return !window->isVisible() ? false : true;
    }

    // 下面这些事件要么自己 connect QQuickWindow 的信号
    // 要么用 QEventFilter 捕获
    std::array<bool, 3> getMouseButton() override {
        return mouseButtons;
    }

    std::array<double, 2> getCursorTranslation() override {
        return {cursorX, cursorY};
    }

    std::array<bool, 7> getKeys() override {
        return keys;
    }

    void mouseCapture(bool capture) override {
        if (window) window->setMouseGrabEnabled(capture);
    }

    void logTranslation(float x, float y) override {
        cursorX = x; cursorY = y;
    }

    void logMovement(float x, float y) override {
        // TODO: 存 movement delta
    }

    // ====== 自己加一层事件 hook ======
    void installEventFilter() {
        if (window)
            window->installEventFilter(this);
    }

protected:
    bool eventFilter(QObject *obj, QEvent *event) override {
        if (obj == window) {
            switch (event->type()) {
            case QEvent::MouseButtonPress:
                // 更新 mouseButtons[]
                break;
            case QEvent::KeyPress:
                // 更新 keys[]
                break;
            default:
                break;
            }
        }
        return QObject::eventFilter(obj, event);
    }

private:
    struct VkContext {
        vk::Instance       instance = VK_NULL_HANDLE;
        vk::PhysicalDevice physicalDevice = VK_NULL_HANDLE;
        vk::Device         device = VK_NULL_HANDLE;
        vk::Queue          queue = VK_NULL_HANDLE;

    };
    VkContext m_context;
    QPointer<QQuickWindow> window;
    std::array<bool, 3> mouseButtons{false, false, false};
    std::array<bool, 7> keys{false, false, false, false, false, false, false};
    double cursorX = 0, cursorY = 0;
};


#endif // QTQUICKWWINDOW_H
