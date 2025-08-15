#ifndef IMAGE_PROVIDER_HPP
#define IMAGE_PROVIDER_HPP
#include <QQuickImageProvider>
#include "media_processor.hpp"

class ProcessedImageProvider : public QQuickImageProvider {
public:
    ProcessedImageProvider(MediaProcessor *processor)
        : QQuickImageProvider(QQuickImageProvider::Image),
        m_processor(processor) {}

    QImage requestImage(const QString &url, QSize *size, const QSize &requestedSize) override {

        // 从MediaProcessor获取处理后的图像
        QImage image = m_processor->getProcessedImage(QUrl(url));

        if (size && !image.isNull()) {
            *size = image.size();
        }

        // 调整大小（如果需要）
        if (requestedSize.isValid() && !image.isNull()) {
            return image.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }

        return image;
    }

    // 添加获取处理图像的方法
    QImage getProcessedImage(const QUrl &imageUrl) {
        return m_processor->getProcessedImage(imageUrl);
    }

private:
    MediaProcessor *m_processor;
};
#endif // IMAGE_PROVIDER_HPP
