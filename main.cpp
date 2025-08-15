#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <media_processor.hpp>
#include <image_provider.hpp>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    // Register our media processor class
    MediaProcessor media_processor;
    qmlRegisterSingletonInstance("MediaProcessor", 1, 0, "MediaProcessorInstance", &media_processor);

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
