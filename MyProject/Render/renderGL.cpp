#include "RenderGL.h"
#include <QDebug>

RenderGL::RenderGL(QWidget* parent)
    : QOpenGLWidget(parent)
{
    // 设置焦点策略，以便接收键盘或滚轮事件（如果需要）
    setFocusPolicy(Qt::StrongFocus);
}

RenderGL::~RenderGL()
{
    cleanup();
}

void RenderGL::cleanup()
{
    // 必须在当前 OpenGL 上下文中清理资源
    makeCurrent();

    // 1. 循环销毁所有子网格资源
    for (GLMesh* mesh : m_glMeshes) {
        mesh->vao.destroy();
        mesh->vbo.destroy();
        mesh->ebo.destroy();
        delete mesh; // 释放堆内存
    }
    m_glMeshes.clear();

    // 2. 销毁 shader
    delete m_program;
    m_program = nullptr;

    doneCurrent();
}

void RenderGL::loadFile(const QString& filepath)
{
    // 1. 使用 ModelLoader 加载数据到 CPU 内存
    QVector<MeshData> cpuMeshes;
    if (!ModelLoader::loadModel(filepath, cpuMeshes)) {
        qWarning() << "Failed to load model:" << filepath;
        return;
    }

    qDebug() << "Model loaded success. Mesh count:" << cpuMeshes.size();

    // 2. 将数据上传到 GPU
    // 必须确保 OpenGL 环境已初始化
    if (isValid()) {
        makeCurrent();

        // 清理旧模型
        for (GLMesh* mesh : m_glMeshes) {
            mesh->vao.destroy();
            mesh->vbo.destroy();
            mesh->ebo.destroy();
            delete mesh;
        }
        m_glMeshes.clear();

        // 遍历所有 CPU 子网格，创建对应的 GPU 资源
        for (const MeshData& meshData : cpuMeshes) {
            GLMesh* gpuMesh = new GLMesh();

            // --- VAO 开始记录 ---
            gpuMesh->vao.create();
            gpuMesh->vao.bind();

            // --- VBO (顶点) ---
            gpuMesh->vbo.create();
            gpuMesh->vbo.bind();
            gpuMesh->vbo.allocate(meshData.vertices.constData(),
                meshData.vertices.size() * sizeof(Vertex));

            // --- EBO (索引) ---
            gpuMesh->ebo.create();
            gpuMesh->ebo.bind();
            gpuMesh->ebo.allocate(meshData.indices.constData(),
                meshData.indices.size() * sizeof(unsigned int));

            // --- 属性指针设置 ---
            // 对应 Shader 中的 layout(location = 0) in vec3 aPos;
            m_program->enableAttributeArray(0);
            m_program->setAttributeBuffer(0, GL_FLOAT, offsetof(Vertex, position), 3, sizeof(Vertex));

            // 对应 Shader 中的 layout(location = 1) in vec3 aNormal;
            m_program->enableAttributeArray(1);
            m_program->setAttributeBuffer(1, GL_FLOAT, offsetof(Vertex, normal), 3, sizeof(Vertex));

            // 记录索引数量用于绘制
            gpuMesh->indexCount = meshData.indices.size();

            // --- VAO 结束记录 ---
            gpuMesh->vao.release();

            // 将准备好的资源加入列表
            m_glMeshes.append(gpuMesh);
        }

        doneCurrent();
        update(); // 触发重绘
    }
}

void RenderGL::initializeGL()
{
    initializeOpenGLFunctions();
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f); // 深灰色背景
    glEnable(GL_DEPTH_TEST); // 开启深度测试

    // --- 创建 Shader ---
    m_program = new QOpenGLShaderProgram();

    // 顶点着色器
    const char* vshader = R"(
        #version 330 core
        layout (location = 0) in vec3 aPos;
        layout (location = 1) in vec3 aNormal;
        
        out vec3 Normal;
        out vec3 FragPos;

        uniform mat4 model;
        uniform mat4 view;
        uniform mat4 projection;

        void main() {
            gl_Position = projection * view * model * vec4(aPos, 1.0);
            FragPos = vec3(model * vec4(aPos, 1.0));
            // 法线矩阵：防止非均匀缩放导致法线变形
            Normal = mat3(transpose(inverse(model))) * aNormal;
        }
    )";

    // 片段着色器 (简单的 Phong 光照)
    const char* fshader = R"(
        #version 330 core
        out vec4 FragColor;
        in vec3 Normal;
        in vec3 FragPos;

        void main() {
            // 参数设置
            vec3 lightColor = vec3(1.0, 1.0, 1.0);
            vec3 objectColor = vec3(0.8, 0.8, 0.8);
            vec3 lightPos = vec3(10.0, 10.0, 10.0);

            // 1. 环境光 (Ambient)
            float ambientStrength = 0.2;
            vec3 ambient = ambientStrength * lightColor;
            
            // 2. 漫反射 (Diffuse)
            vec3 norm = normalize(Normal);
            vec3 lightDir = normalize(lightPos - FragPos);
            float diff = max(dot(norm, lightDir), 0.0);
            vec3 diffuse = diff * lightColor;
            
            // 合成
            vec3 result = (ambient + diffuse) * objectColor;
            FragColor = vec4(result, 1.0);
        }
    )";

    m_program->addShaderFromSourceCode(QOpenGLShader::Vertex, vshader);
    m_program->addShaderFromSourceCode(QOpenGLShader::Fragment, fshader);
    m_program->link();
}

void RenderGL::resizeGL(int w, int h)
{
    m_projection.setToIdentity();
    // 45度视场角，宽高比，近裁剪面0.1，远裁剪面1000
    m_projection.perspective(45.0f, GLfloat(w) / h, 0.1f, 1000.0f);
}

void RenderGL::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (!m_program || m_glMeshes.isEmpty()) return;

    m_program->bind();

    // 1. 视图矩阵 (摄像机位置)
    m_view.setToIdentity();
    m_view.translate(0.0f, 0.0f, m_zoom); // 根据 zoom 变量缩放

    // 2. 模型矩阵 (物体旋转)
    m_model.setToIdentity();
    m_model.rotate(m_xRot, 1.0f, 0.0f, 0.0f);
    m_model.rotate(m_yRot, 0.0f, 1.0f, 0.0f);
    // 可选：在这里添加缩放，如果模型太大
    // m_model.scale(0.1f); 

    // 3. 传递 Uniform
    m_program->setUniformValue("projection", m_projection);
    m_program->setUniformValue("view", m_view);
    m_program->setUniformValue("model", m_model);

    // 4. 循环绘制所有子网格
    for (GLMesh* mesh : m_glMeshes) {
        QOpenGLVertexArrayObject::Binder vaoBinder(&mesh->vao);

        // 绘制三角形
        glDrawElements(GL_TRIANGLES, mesh->indexCount, GL_UNSIGNED_INT, nullptr);
    }

    m_program->release();
}

// --- 鼠标交互事件 ---

void RenderGL::mousePressEvent(QMouseEvent* e)
{
    m_lastPos = e->pos();
}

void RenderGL::mouseMoveEvent(QMouseEvent* e)
{
    int dx = e->pos().x() - m_lastPos.x();
    int dy = e->pos().y() - m_lastPos.y();

    if (e->buttons() & Qt::LeftButton) {
        // 左键旋转
        m_xRot += dy * 0.5f;
        m_yRot += dx * 0.5f;
        update();
    }
    m_lastPos = e->pos();
}

void RenderGL::wheelEvent(QWheelEvent* e)
{
    // 滚轮缩放
    float delta = e->angleDelta().y() / 120.0f;
    m_zoom += delta;

    // 限制一下缩放范围，防止穿模
    if (m_zoom > -0.1f) m_zoom = -0.1f;
    if (m_zoom < -100.0f) m_zoom = -100.0f;

    update();
}