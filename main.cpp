#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QtQuick/QQuickWindow>
#include <media_processor.hpp>
#include <image_provider.hpp>
#include <vulkan_item.hpp>
#include <spdlog/spdlog.h>

int main(int argc, char *argv[])
{
    spdlog::set_level(spdlog::level::debug);
    spdlog::debug("Hello!");
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    // Register our media processor class
    MediaProcessor media_processor;
    qmlRegisterSingletonInstance("MediaProcessor", 1, 0, "MediaProcessorInstance", &media_processor);

    // 初始化 Vulkan 实例
    // QVulkanInstance inst;
    // if (!inst.create()) {
    //     qFatal("Failed to create Vulkan instance: %d", inst.errorCode());
    // }
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Vulkan);

    // 注册 QML 类型
    qmlRegisterType<VulkanItem>("CustomVulkan", 1, 0, "VulkanItem");


    // connect error handler for qml engine
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule("first_qt_quick_app", "Main");

    // add image provider hold our processor instance
    engine.addImageProvider("provider", new ProcessedImageProvider(&media_processor));

    return app.exec();
}
