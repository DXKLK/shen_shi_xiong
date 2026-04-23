#include "MainWindow.h"
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QFileDialog>
#include <QDebug>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    // 1. 设置窗口基本属性
    this->resize(1024, 768);
    this->setWindowTitle("Qt Assimp OpenGL Viewer");

    // 2. --- 你的核心代码 ---
    // 创建渲染窗口对象
    m_glWidget = new RenderGL(this);

    // 将其设置为中心部件 (铺满整个窗口)
    setCentralWidget(m_glWidget);

    // 3. 启动时自动加载 (可选)
    // ⚠️请修改为你硬盘上真实的路径，例如 "D:/Models/cube.obj"
    QString defaultPath = "C:/Users/shenzhen/Desktop/Gripper.stl";

    // 简单的检查文件是否存在，防止报错
    if (QFile::exists(defaultPath)) {
        m_glWidget->loadFile(defaultPath);
    }
    else {
        qDebug() << "Default file not found, waiting for user input...";
    }

    // 4. --- 添加一个菜单栏 (为了方便手动打开文件) ---
    QMenu* fileMenu = menuBar()->addMenu("File");
    QAction* openAct = fileMenu->addAction("Open Model...");

    // 连接信号槽：点击菜单 -> 弹出文件选择框 -> 加载模型
    connect(openAct, &QAction::triggered, this, [this]() {
        QString fileName = QFileDialog::getOpenFileName(this,
            "Open 3D Model", "",
            "3D Files (*.obj *.fbx *.dae *.gltf *.ply *.stl)");

        if (!fileName.isEmpty()) {
            m_glWidget->loadFile(fileName);
        }
        });
}

MainWindow::~MainWindow()
{
}