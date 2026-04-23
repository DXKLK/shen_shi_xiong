#include "ModelLoader.h"

// 加载函数：输入文件路径，输出 MeshData
bool ModelLoader::loadModel(const QString& path, QVector<MeshData>& outMeshes) {
    Assimp::Importer importer;

    // 修改点 2: 添加 aiProcess_PreTransformVertices
    // 这个 Flag 非常重要！它会把复杂的节点变换矩阵（旋转/缩放）直接“烘焙”到顶点坐标里。
    // 这样我们就不用处理复杂的场景树结构，直接画出来位置就是对的。
    const aiScene* scene = importer.ReadFile(path.toStdString(),
        aiProcess_Triangulate |
        aiProcess_GenSmoothNormals |
        aiProcess_FlipUVs |
        aiProcess_JoinIdenticalVertices |
        aiProcess_PreTransformVertices);

    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        qCritical() << "Assimp Load Error:" << importer.GetErrorString();
        return false;
    }

    outMeshes.clear();

    // 修改点 3: 启动递归处理
    processNode(scene->mRootNode, scene, outMeshes);
    return true;
}


void ModelLoader::processNode(aiNode* node, const aiScene* scene, QVector<MeshData>& outMeshes)
{
    // 1. 处理当前节点包含的所有网格
    for (unsigned int i = 0; i < node->mNumMeshes; i++) {
        // node->mMeshes[i] 存的是一个索引，指向 scene->mMeshes 里的实际数据
        aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
        outMeshes.push_back(processMesh(mesh));
    }

    // 2. 递归处理子节点 (Children)
    for (unsigned int i = 0; i < node->mNumChildren; i++) {
        processNode(node->mChildren[i], scene, outMeshes);
    }
}
MeshData ModelLoader::processMesh(aiMesh* mesh)
{
    MeshData newMesh;
    newMesh.name = mesh->mName.C_Str();
    // --- 提取顶点 ---
    for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
        Vertex vertex;
        vertex.position.setX(mesh->mVertices[i].x);
        vertex.position.setY(mesh->mVertices[i].y);
        vertex.position.setZ(mesh->mVertices[i].z);
        if (mesh->HasNormals()) {
            vertex.normal.setX(mesh->mNormals[i].x);
            vertex.normal.setY(mesh->mNormals[i].y);
            vertex.normal.setZ(mesh->mNormals[i].z);
        }
        else 
            vertex.normal = QVector3D(0, 0, 0);

        newMesh.vertices.push_back(vertex);
    }

    // --- 提取索引 ---
    for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
        aiFace face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++) {
            newMesh.indices.push_back(face.mIndices[j]);
        }
    }
    return newMesh;
}

