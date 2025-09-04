#include "media_processor.hpp"
#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <QThread>

MediaProcessor::MediaProcessor(QObject *parent)
    : QObject(parent),
    m_processingWatcher(new QFutureWatcher<void>(this)),
    m_galleryWatcher(new QFutureWatcher<void>(this))
{
    // 连接处理完成信号
    connect(m_processingWatcher, &QFutureWatcher<void>::finished, this, [this]() {
        qDebug() << "Image processing tasks completed";
    });

    connect(m_galleryWatcher, &QFutureWatcher<void>::finished, this, [this]() {
        emit galleryMediaLoaded(m_mediaList);
    });
}

MediaProcessor::~MediaProcessor() {
    // 确保所有异步任务完成
    if (m_processingWatcher && m_processingWatcher->isRunning()) {
        m_processingWatcher->waitForFinished();
    }
    if (m_galleryWatcher && m_galleryWatcher->isRunning()) {
        m_galleryWatcher->waitForFinished();
    }
}

void MediaProcessor::loadGalleryMedia() {
    // 如果已经有任务在运行，先取消
    if (m_galleryWatcher->isRunning()) {
        m_galleryWatcher->cancel();
        m_galleryWatcher->waitForFinished();
    }

    // 启动异步任务加载媒体
    m_mediaList.clear();
    auto future = QtConcurrent::run([this]() {
        QStringList pictureLocations = QStandardPaths::standardLocations(QStandardPaths::PicturesLocation);
        QStringList videoLocations = QStandardPaths::standardLocations(QStandardPaths::MoviesLocation);

        // 遍历图片目录
        for (const QString &location : pictureLocations) {
            if (QThread::currentThread()->isInterruptionRequested()) return;
            qDebug() << "open picture location: " << location;
            QDir dir(location);
            for (const QFileInfo &file : dir.entryInfoList({"*.jpg", "*.png", "*.jpeg"}, QDir::Files)) {
                if (QThread::currentThread()->isInterruptionRequested()) return;
                m_mediaList.append(QUrl::fromLocalFile(QUrl::toPercentEncoding(file.absoluteFilePath())));
                // qDebug() << "Appended a media: " << file.absoluteFilePath();
            }
        }

        // 遍历视频目录
        for (const QString &location : std::as_const(videoLocations)) {
            if (QThread::currentThread()->isInterruptionRequested()) return;

            QDir dir(location);
            for (const QFileInfo &file : dir.entryInfoList({"*.mp4", "*.mov", "*.avi"}, QDir::Files)) {
                if (QThread::currentThread()->isInterruptionRequested()) return;
                m_mediaList.append(QUrl::fromLocalFile(QUrl::toPercentEncoding(file.absoluteFilePath())));
            }
        }
    });

    m_galleryWatcher->setFuture(future);
}

void MediaProcessor::applyFilter(const QUrl &imageUrl, const QString &filter) {
    // 发送处理开始信号
    emit imageProcessingStarted(imageUrl);

    // 创建处理任务
    ImageProcessingTask task{imageUrl, filter};

    // 启动异步处理
    auto future = QtConcurrent::run(&MediaProcessor::processImageInBackground, this, task);
    m_processingWatcher->setFuture(future);
}

void MediaProcessor::processImageInBackground(const MediaProcessor::ImageProcessingTask &task) {
    try {
        // 将encoding后的url转换为path形式
        auto imagePath = QUrl::fromPercentEncoding(task.imageUrl.toLocalFile().toLocal8Bit());
        qDebug() << "imagePath: " << imagePath;

        QImage original(imagePath);
        qDebug() << "original ptr: " << original.bits();
        qDebug() << "original bits: " << original.bits()[0] << original.bits()[1] << original.bits()[2];
        if (original.isNull()) {
            emit imageProcessingFailed(task.imageUrl, "Failed to load image");
            return;
        }

        cv::Mat mat = QImageToCvMat(original);
        qDebug() << "mat ptr: " << mat.data;
        qDebug() << "mat bits: " << mat.data[0] << mat.data[1] << mat.data[2];

        if (task.filter == "grayscale") {
            cv::cvtColor(mat, mat, cv::COLOR_BGR2GRAY);
        } else if (task.filter == "sepia") {
            cv::Mat kernel = (cv::Mat_<float>(4,4) <<
                                0.272,  0.534,  0.131,  0,
                                0.349,  0.686,  0.168,  0,
                                0.393,  0.769,  0.189,  0,
                                0,      0,      0,      1);
            if (mat.elemSize() == 3) {
                kernel = kernel(cv::Rect(0, 0, 3, 3)); // slice to 3*3
            }
            cv::transform(mat, mat, kernel);
        } else if (task.filter == "blur") {
            cv::GaussianBlur(mat, mat, cv::Size(15, 15), 0);
        }

        QImage result = cvMatToQImage(mat, original.format());
        qDebug() << "result ptr: " << result.bits();
        qDebug() << "result bits: " << result.bits()[0] << result.bits()[1] << result.bits()[2];

        // 返回处理后的imageUrl
        // 在后缀名前拼接字符串
        auto suffix_idx = imagePath.lastIndexOf(".");
        QString processedImagePath = imagePath.left(suffix_idx) + "_" + task.filter + imagePath.mid(suffix_idx);
        qDebug() << "processedImagePath: " << processedImagePath;

        auto imageUrl = QUrl::fromLocalFile(QUrl::toPercentEncoding(processedImagePath));
        // 安全存储结果
        {
            QMutexLocker locker(&m_mutex);
            m_processedImages[imageUrl] = result;
        }
        qDebug() << "processed image url: " << imageUrl;

        // 发送处理完成信号
        emit imageProcessed(imageUrl, result);

    } catch (const cv::Exception& e) {
        qDebug() << QString("OpenCV error: %1").arg(e.what());
        emit imageProcessingFailed(task.imageUrl, QString("OpenCV error: %1").arg(e.what()));
    } catch (const std::exception& e) {
        qDebug() << QString("Processing error: %1").arg(e.what());
        emit imageProcessingFailed(task.imageUrl, QString("Processing error: %1").arg(e.what()));
    }
}

void MediaProcessor::saveProcessedImage(const QUrl &imagePath) {
    QImage imageToSave;

    // 安全获取处理后的图像
    {
        QMutexLocker locker(&m_mutex);
        if (!m_processedImages.contains(imagePath)) {
            emit imageSaved(imagePath, false);
            return;
        }
        imageToSave = m_processedImages[imagePath];
    }

    // 启动异步保存任务
    auto _ = QtConcurrent::run([this, imagePath, imageToSave]() {
        QString savePath = imagePath.toLocalFile();
        bool success = imageToSave.save(savePath);
        emit imageSaved(imagePath, success);
    });
}

void MediaProcessor::extractVideoFrame(const QUrl &videoPath, int position) {
    // 启动异步视频帧提取
    auto _ = QtConcurrent::run([this, videoPath, position]() {
        try {
            cv::VideoCapture cap(videoPath.toLocalFile().toStdString());
            if (!cap.isOpened()) {
                qWarning() << "Failed to open video:" << videoPath;
                return;
            }

            int totalFrames = cap.get(cv::CAP_PROP_FRAME_COUNT);
            int targetFrame = position * totalFrames / 100;
            cap.set(cv::CAP_PROP_POS_FRAMES, targetFrame);

            cv::Mat frame;
            if (cap.read(frame)) {
                QImage result = cvMatToQImage(frame, QImage::Format_RGB32);
                emit videoFrameExtracted(videoPath, result);
            }
        } catch (const cv::Exception& e) {
            qWarning() << "Video processing error:" << e.what();
        }
    });
}

QImage MediaProcessor::getProcessedImage(const QUrl &imageUrl) {
    QMutexLocker locker(&m_mutex);
    auto image = m_processedImages.value(imageUrl, QImage());
    return image;
}


// Helper functions
QImage MediaProcessor::cvMatToQImage(const cv::Mat &mat, QImage::Format format) {
    if (mat.type() == CV_8UC1) {
        return QImage(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8).copy(); // let QImage hold data to prevent nullptr, the deep copy is NECESSARY!
    } else if (mat.type() == CV_8UC3) {
        cv::Mat rgb;
        cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
        QImage img(rgb.data, rgb.cols, rgb.rows, rgb.step, QImage::Format_RGB888);
        return img.copy(); // let QImage hold data to prevent nullptr, the deep copy is NECESSARY!
    } else if (mat.type() == CV_8UC4) {
        cv::Mat rgb = mat;
        QImage img(rgb.data, rgb.cols, rgb.rows, rgb.step, format);
        return img.copy(); // let QImage hold data to prevent nullptr, the deep copy is NECESSARY!
    }
    qWarning() << __FILE__ << ":" << __LINE__ << ": " << " Warning: Unhandled mat format: " << mat.type();
    return QImage();
}

cv::Mat MediaProcessor::QImageToCvMat(const QImage &image) {
    cv::Mat mat;
    switch (image.format()) {
    case QImage::Format_RGB32:
    case QImage::Format_ARGB32:
        mat = cv::Mat(image.height(), image.width(), CV_8UC4,
                      const_cast<uchar*>(image.bits()),
                      image.bytesPerLine());
        break;
    case QImage::Format_RGB888:
        mat = cv::Mat(image.height(), image.width(), CV_8UC3,
                      const_cast<uchar*>(image.bits()),
                      image.bytesPerLine());
        cv::cvtColor(mat, mat, cv::COLOR_RGB2BGR);
        break;
    case QImage::Format_Grayscale8:
        mat = cv::Mat(image.height(), image.width(), CV_8UC1,
                      const_cast<uchar*>(image.bits()),
                      image.bytesPerLine());
        break;
    default:
        qWarning() << __FILE__ << ":" << __LINE__ << ": " << " Warning: Unhandled image format: " << image.format();
        break;
    }
    return mat;
}
