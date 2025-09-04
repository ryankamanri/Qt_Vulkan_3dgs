import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQml 2.15
import QtMultimedia
import MediaProcessor 1.0
import CustomVulkan 1.0

ApplicationWindow {
    id: mainWindow
    width: 320
    height: 700
    visible: true
    title: "Qt Gallery Editor"

    property string currentMedia: ""
    property bool isImage: true
    property bool isProcessing: false


    Connections {
        target: MediaProcessorInstance

        function onGalleryMediaLoaded(media) {
            galleryModel.clear();
            for (var i = 0; i < media.length; i++) {
                galleryModel.append({"mediaUrl": media[i]});
            }
        }

        function onImageProcessingStarted(imageUrl) {
            isProcessing = true;
            processingOverlay.visible = true;
            // processingOverlay.text = "处理中: " + Qt.resolvedUrl(imageUrl).fileName;
        }

        function onImageProcessed(imageUrl, image) {
            isProcessing = false;
            processingOverlay.visible = false;
            imageUrl = imageUrl.toString();
            console.log("imageUrl: " + imageUrl);
            console.log("currentMedia: " + currentMedia);
            // 更新当前预览
            imagePreview.source = "";
            imagePreview.source = "image://provider/" + imageUrl;
            console.log("imagePreview.source: " + imagePreview.source);
        }

        function onImageProcessingFailed(imageUrl, error) {
            isProcessing = false;
            processingOverlay.visible = false;
            errorText.text = "处理失败: " + error;
            errorDialog.open();
        }

        function onVideoFrameExtracted(videoPath, frame) {
            // 更新视频预览帧
            // if (currentMedia === videoPath.toString()) {
            videoPreviewFrame.source = "";
            videoPreviewFrame.source = "image://provider/" + videoPath.toString();
            // }
        }

        function onImageSaved(imageUrl, success) {
            if (success) {
                saveStatus.text = "保存成功: " + Qt.resolvedUrl(imageUrl).fileName;
            } else {
                saveStatus.text = "保存失败: " + Qt.resolvedUrl(imageUrl).fileName;
            }
            saveStatus.open();
        }
    }

    // 处理状态覆盖层
    Rectangle {
        id: processingOverlay
        anchors.fill: parent
        color: "#80000000"
        visible: false
        z: 100

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 20

            BusyIndicator {
                Layout.alignment: Qt.AlignCenter
                running: true
                width: 80
                height: 80
            }

            Label {
                id: processingText
                text: "正在处理..."
                color: "white"
                font.pixelSize: 24
                Layout.alignment: Qt.AlignCenter
            }
        }
    }

    // 错误对话框
    Dialog {
        id: errorDialog
        title: "错误"
        modal: true
        standardButtons: Dialog.Ok
        anchors.centerIn: parent

        Label {
            id: errorText
            wrapMode: Text.Wrap
        }
    }

    // 保存状态提示
    Popup {
        id: saveStatus
        anchors.centerIn: parent
        width: 300
        height: 100
        modal: false
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

        Label {
            anchors.centerIn: parent
            text: "保存状态"
        }
    }

    // 图像提供器用于显示处理后的图像
    Image {
        id: dummy
        visible: false
        source: "image://provider/dummy"
    }

    property var processedImage: null
    property var extractedFrame: null

    // 媒体模型
    ListModel { id: galleryModel }

    // 主布局
    SwipeView {
        id: swipeView
        anchors.fill: parent

        Page{
            title: "Page 1"
            SplitView {
                anchors.fill: parent
                orientation: Qt.Vertical

                // 左侧 - 媒体库
                Rectangle {
                    id: galleryPanel
                    width: 300
                    SplitView.minimumHeight: 200
                    SplitView.maximumHeight: 400
                    color: "#f0f0f0"

                    ColumnLayout {
                        anchors.fill: parent
                        spacing: 10

                        Label {
                            text: "媒体库"
                            font.bold: true
                            font.pixelSize: 18
                            Layout.alignment: Qt.AlignCenter
                        }

                        Button {
                            text: "刷新相册"
                            Layout.fillWidth: true
                            onClicked: {
                                var media = MediaProcessorInstance.getGalleryMedia();
                                galleryModel.clear();
                                for (var i = 0; i < media.length; i++) {
                                    galleryModel.append({"mediaUrl": media[i]});
                                }
                            }
                        }

                        ScrollView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true

                            GridView {
                                id: galleryView
                                model: galleryModel
                                cellWidth: 100
                                cellHeight: 100

                                delegate: Item {
                                    width: 90
                                    height: 90

                                    Image {
                                        anchors.fill: parent
                                        anchors.margins: 5
                                        source: decodeURIComponent(model.mediaUrl)
                                        fillMode: Image.PreserveAspectCrop

                                        MouseArea {
                                            anchors.fill: parent
                                            onClicked: {
                                                currentMedia = model.mediaUrl.toString();
                                                console.log("currentMedia = " + currentMedia)
                                                isImage = model.mediaUrl.toString().toLowerCase().match(/\.(jpg|jpeg|png|gif)$/);
                                                if (isImage) {
                                                    imagePreview.source = decodeURIComponent(model.mediaUrl);
                                                } else {
                                                    videoPlayer.source = decodeURIComponent(model.mediaUrl);
                                                }
                                            }
                                        }
                                    }

                                    Rectangle {
                                        visible: !isImage
                                        width: 30
                                        height: 30
                                        radius: 15
                                        color: "#80000000"
                                        anchors.centerIn: parent

                                        Image {
                                            source: "qrc:/resources/play.jpg"
                                            anchors.centerIn: parent
                                            width: 20
                                            height: 20
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // 右侧 - 预览和编辑区
                Rectangle {
                    id: previewPanel
                    SplitView.fillHeight: true
                    color: "#333"

                    StackLayout {
                        id: previewStack
                        anchors.fill: parent
                        currentIndex: isImage ? 0 : 1

                        // 图片预览和编辑
                        Item {
                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 10

                                Image {
                                    id: imagePreview
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    fillMode: Image.PreserveAspectFit
                                    cache: false
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.margins: 10

                                    Button {
                                        text: "原图"
                                        onClicked: {
                                            imagePreview.source = decodeURIComponent(currentMedia);
                                        }
                                    }

                                    Button {
                                        text: "灰度"
                                        onClicked: {
                                            MediaProcessorInstance.applyFilter(currentMedia, "grayscale");
                                        }
                                    }

                                    Button {
                                        text: "复古"
                                        onClicked: {
                                            MediaProcessorInstance.applyFilter(currentMedia, "sepia");
                                        }
                                    }

                                    Button {
                                        text: "模糊"
                                        onClicked: {
                                            MediaProcessorInstance.applyFilter(currentMedia, "blur");
                                        }
                                    }

                                    Button {
                                        text: "保存"
                                        highlighted: true
                                        onClicked: {
                                            MediaProcessorInstance.saveProcessedImage(currentMedia, processedImage);
                                        }
                                    }
                                }
                            }
                        }

                        // 视频预览和编辑
                        Item {
                            ColumnLayout {
                                anchors.fill: parent
                                spacing: 10

                                VideoOutput {
                                    id: videoOutput
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    // source: videoPlayer
                                }

                                Image {
                                    id: videoPreviewFrame
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    fillMode: Image.PreserveAspectFit
                                    visible: false
                                }

                                Slider {
                                    id: videoSlider
                                    Layout.fillWidth: true
                                    Layout.margins: 10
                                    from: 0
                                    to: 100
                                    value: 0

                                    onValueChanged: {
                                        if (pressed) {
                                            MediaProcessorInstance.extractVideoFrame(currentMedia, value);
                                            videoPreviewFrame.visible = true;
                                        } else {
                                            videoPreviewFrame.visible = false;
                                        }
                                    }
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    Layout.margins: 10

                                    Button {
                                        text: videoPlayer.playbackState === MediaPlayer.PlayingState ? "暂停" : "播放"
                                        onClicked: {
                                            if (videoPlayer.playbackState === MediaPlayer.PlayingState) {
                                                videoPlayer.pause();
                                            } else {
                                                videoPlayer.play();
                                            }
                                        }
                                    }

                                    Button {
                                        text: "截图"
                                        onClicked: {
                                            MediaProcessorInstance.extractVideoFrame(currentMedia, videoSlider.value);
                                            videoPreviewFrame.visible = true;
                                        }
                                    }
                                }
                            }

                            MediaPlayer {
                                id: videoPlayer
                                audioOutput: AudioOutput {}
                                videoOutput: videoOutput

                                onPositionChanged: {
                                    if (!videoSlider.pressed) {
                                        videoSlider.value = (position / duration) * 100;
                                    }
                                }

                                onDurationChanged: {
                                    videoSlider.to = duration > 0 ? 100 : 0;
                                }
                            }
                        }
                    }
                }
            }
        } // page 1

        Page {
            title: "Page 2"

            VulkanItem {
                anchors.fill: parent
            }

            Label {
                text: "This is Vulkan page\n->swipe right to return"
                anchors.centerIn: parent
                color: "black"
                font.pixelSize: 20
            }
        } // page 2
    } // swipelayout

    PageIndicator {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizentalCenter
        count: swipeView.count
        currentIndex: swipeView.currentIndex
    }


    Component.onCompleted: {
        MediaProcessorInstance.loadGalleryMedia();
    }

}
