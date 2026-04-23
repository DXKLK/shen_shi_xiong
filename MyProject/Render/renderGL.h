#ifndef RENDERGL_H
#define RENDERGL_H
#pragma once

#include <QOpenGLWidget>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QMatrix4x4>
#include <QMouseEvent>
#include <QVector>
// 引入之前定义的 ModelLoader
#include "ModelLoader.h"

// --- 内部辅助结构：管理单个子网格的显存资源 ---
struct GLMesh {
    QOpenGLVertexArrayObject vao;
    QOpenGLBuffer vbo;
    QOpenGLBuffer ebo;
    int indexCount;

    GLMesh() : vbo(QOpenGLBuffer::VertexBuffer), ebo(QOpenGLBuffer::IndexBuffer), indexCount(0) {}
    // 显式禁用拷贝，防止资源管理混乱
    Q_DISABLE_COPY(GLMesh)
};

class RenderGL : public QOpenGLWidget, protected QOpenGLExtraFunctions
{
    Q_OBJECT

public:
    explicit RenderGL(QWidget* parent = nullptr);
    ~RenderGL();

    // 对外接口：加载模型文件
    void loadFile(const QString& filepath);

protected:
    // OpenGL 核心流程
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    // 鼠标交互
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void wheelEvent(QWheelEvent* e) override; // 增加滚轮缩放功能

private:
    void cleanup(); // 资源清理函数

    // shader 程序
    QOpenGLShaderProgram* m_program = nullptr;

    // 存储所有子网格的 GPU 资源指针
    // 使用指针存储是为了方便管理生命周期，避免 QVector 扩容时的拷贝问题
    QVector<GLMesh*> m_glMeshes;

    // 变换矩阵
    QMatrix4x4 m_projection;
    QMatrix4x4 m_view;
    QMatrix4x4 m_model;

    // 交互变量
    QPoint m_lastPos;
    float m_xRot = 0.0f;
    float m_yRot = 0.0f;
    float m_zoom = -5.0f; // 摄像机距离
};

#endif

