#ifndef MEDIA_PROCESSOR_HPP
#define MEDIA_PROCESSOR_HPP

#include <QObject>
#include <QImage>
#include <QUrl>
#include <QMediaPlayer>
#include <QMutex>
#include <QFuture>
#include <QtConcurrent>
#include <opencv2/opencv.hpp>

class MediaProcessor : public QObject {
    Q_OBJECT

public:
    explicit MediaProcessor(QObject *parent = nullptr);
    ~MediaProcessor();

    Q_INVOKABLE void loadGalleryMedia();
    Q_INVOKABLE void applyFilter(const QUrl &imagePath, const QString &filter);
    Q_INVOKABLE void saveProcessedImage(const QUrl &imagePath);
    Q_INVOKABLE void extractVideoFrame(const QUrl &videoPath, int position);

    QImage getProcessedImage(const QUrl &imageUrl);

signals:
    void galleryMediaLoaded(const QList<QUrl> &media);
    void imageProcessingStarted(const QUrl &imagePath);
    void imageProcessed(const QUrl &imagePath, const QImage &image);
    void imageProcessingFailed(const QUrl &imagePath, const QString &error);
    void videoFrameExtracted(const QUrl &videoPath, const QImage &frame);
    void imageSaved(const QUrl &imagePath, bool success);

private:
    struct ImageProcessingTask {
        QUrl imageUrl;
        QString filter;
    };

    QImage cvMatToQImage(const cv::Mat &mat, QImage::Format format);
    cv::Mat QImageToCvMat(const QImage &image);
    void processImageInBackground(const ImageProcessingTask &task);

    QMutex m_mutex;
    QMap<QUrl, QImage> m_processedImages; // 存储每个URL的处理结果
    QFutureWatcher<void> *m_processingWatcher;
    QFutureWatcher<void> *m_galleryWatcher;
    QList<QUrl> m_mediaList;
};
#endif // MEDIA_PROCESSOR_HPP
