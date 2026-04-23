#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "renderGL.h" // 引用你的渲染窗口类

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private:
    RenderGL* m_glWidget; // 保存指针，以便后续调用
};

#endif // MAINWINDOW_H