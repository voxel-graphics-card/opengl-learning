#include "model.hpp"

#include "../../core/logging/logger.hpp"

#include <cstddef>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

namespace renderer::model {

namespace {

constexpr glm::vec3 DEFAULT_COLOR{1.0F, 1.0F, 1.0F};

void append_mesh(const aiMesh &source, Data &data) {
    const auto baseVertex = static_cast<unsigned int>(data.vertices.size());

    for (unsigned int i = 0; i < source.mNumVertices; ++i) {
        const aiVector3D &position = source.mVertices[i];

        glm::vec3 color = DEFAULT_COLOR;
        if (source.HasVertexColors(0) && source.mColors[0] != nullptr) {
            const aiColor4D &sourceColor = source.mColors[0][i];
            color = glm::vec3{sourceColor.r, sourceColor.g, sourceColor.b};
        }

        glm::vec3 normal{0.0F, 0.0F, 1.0F};
        if (source.HasNormals() && source.mNormals != nullptr) {
            const aiVector3D &sourceNormal = source.mNormals[i];
            normal = glm::vec3{sourceNormal.x, sourceNormal.y, sourceNormal.z};
        }

        glm::vec2 uv{0.0F, 0.0F};
        if (source.HasTextureCoords(0) && source.mTextureCoords[0] != nullptr) {
            const aiVector3D &sourceUv = source.mTextureCoords[0][i];
            uv = glm::vec2{sourceUv.x, sourceUv.y};
        }

        data.vertices.push_back({.Position = glm::vec3{position.x, position.y, position.z},
                                 .Color = color,
                                 .Normal = normal,
                                 .UV = uv});
    }

    for (unsigned int i = 0; i < source.mNumFaces; ++i) {
        const aiFace &face = source.mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; ++j) {
            data.indices.push_back(baseVertex + face.mIndices[j]);
        }
    }
}

}  // namespace

auto load(const char *path) -> Data {
    Assimp::Importer importer;
    const aiScene *scene =
        importer.ReadFile(path, aiProcess_Triangulate);

    if (scene == nullptr || scene->mRootNode == nullptr || scene->mNumMeshes == 0) {
        KERROR("Model load failed ({}): {}", path, importer.GetErrorString());
        return {};
    }

    Data data{};
    for (unsigned int meshIndex = 0; meshIndex < scene->mNumMeshes; ++meshIndex) {
        const aiMesh *source = scene->mMeshes[meshIndex];
        if (source != nullptr) {
            append_mesh(*source, data);
        }
    }

    KINFO("Loaded {}: {} vertices, {} indices from {} mesh(es)", path, data.vertices.size(),
          data.indices.size(), scene->mNumMeshes);

    return data;
}

}  // namespace renderer::model
