#include "rulerimagewidget.h"

#include <QApplication>
#include <QMainWindow>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>
#include <QFileDialog>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QMainWindow mainWindow;
    mainWindow.setWindowTitle("Ruler Image Widget");

    QWidget *centralWidget = new QWidget(&mainWindow);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    RulerImageWidget *rulerWidget = new RulerImageWidget(centralWidget);
    mainLayout->addWidget(rulerWidget, 1);

    // 底部按钮栏
    QWidget *toolBar = new QWidget(centralWidget);
    toolBar->setFixedHeight(40);
    QHBoxLayout *toolLayout = new QHBoxLayout(toolBar);
    toolLayout->setContentsMargins(6, 4, 6, 4);
    toolLayout->setSpacing(6);

    QPushButton *btnLoad = new QPushButton("加载图片", toolBar);
    QPushButton *btnRoiMode = new QPushButton("ROI选择", toolBar);
    QPushButton *btnCrop = new QPushButton("裁剪", toolBar);
    btnRoiMode->setCheckable(true);
    btnCrop->setEnabled(false);

    toolLayout->addWidget(btnLoad);
    toolLayout->addWidget(btnRoiMode);
    toolLayout->addWidget(btnCrop);
    toolLayout->addStretch();

    mainLayout->addWidget(toolBar);

    // 加载图片
    QObject::connect(btnLoad, &QPushButton::clicked, [&]() {
        QString filePath = QFileDialog::getOpenFileName(
            &mainWindow,
            "选择图片",
            "",
            "图片文件 (*.png *.jpg *.jpeg *.bmp *.gif *.tiff *.tif *.webp);;所有文件 (*)"
        );
        if (filePath.isEmpty()) return;
        if (!rulerWidget->loadImageFromFile(filePath)) {
            QMessageBox::warning(&mainWindow, "加载失败", "无法加载所选图片文件。");
        }
        // 加载新图后退出ROI模式
        btnRoiMode->setChecked(false);
        rulerWidget->setRoiMode(false);
        btnCrop->setEnabled(false);
    });

    // ROI模式切换
    QObject::connect(btnRoiMode, &QPushButton::toggled, [&](bool checked) {
        rulerWidget->setRoiMode(checked);
        if (!checked) btnCrop->setEnabled(false);
    });

    // 选区变化时启用裁剪按钮
    QObject::connect(rulerWidget, &RulerImageWidget::roiChanged, [&]() {
        btnCrop->setEnabled(true);
    });

    // 裁剪
    QObject::connect(btnCrop, &QPushButton::clicked, [&]() {
        QImage cropped = rulerWidget->getCroppedImage();
        if (cropped.isNull()) {
            QMessageBox::warning(&mainWindow, "裁剪失败", "请先选择有效的裁剪区域。");
            return;
        }

        QString savePath = QFileDialog::getSaveFileName(
            &mainWindow,
            "保存裁剪图片",
            "",
            "PNG (*.png);;JPEG (*.jpg);;BMP (*.bmp);;所有文件 (*)"
        );
        if (savePath.isEmpty()) return;

        if (!cropped.save(savePath)) {
            QMessageBox::warning(&mainWindow, "保存失败", "无法保存裁剪后的图片。");
        } else {
            QMessageBox::information(&mainWindow, "成功", "裁剪图片已保存。");
        }
    });

    mainWindow.setCentralWidget(centralWidget);
    mainWindow.resize(900, 650);

    rulerWidget->loadImageFromFile(":/pictures/1.jpg");

    mainWindow.show();

    return a.exec();
}
