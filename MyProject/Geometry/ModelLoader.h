#ifndef MODELLOADER_H
#define MODELLOADER_H

#include <QVector>
#include <QVector3D>
#include <QString>
#include <QDebug>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
struct Vertex {
	QVector3D position; // 位置 (layout 0)
	QVector3D normal;   // 法线 (layout 1)
};

// 2. 定义网格数据包
struct MeshData {
	QVector<Vertex> vertices;
	QVector<unsigned int> indices;
	QString name;
};

class ModelLoader {
public:
	ModelLoader() = delete;
	static bool loadModel(const QString& path, QVector<MeshData>& outMeshes);

private:
	static void processNode(aiNode* node, const aiScene* scene, QVector<MeshData>& outMeshes);
	static MeshData processMesh(aiMesh* mesh);

};

#endif