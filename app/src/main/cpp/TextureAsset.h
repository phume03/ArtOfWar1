#ifndef ANDROIDGLINVESTIGATIONS_TEXTUREASSET_H
#define ANDROIDGLINVESTIGATIONS_TEXTUREASSET_H

#include <GLES3/gl3.h>
#include <android/asset_manager.h>
#include <memory>
#include <string>
#include <vector>

class TextureAsset {
public:
    static std::shared_ptr<TextureAsset> loadAsset(AAssetManager *assetManager, const std::string &assetPath);

    // New: Generate a texture via code
    static std::shared_ptr<TextureAsset> generateProcedural(int width, int height, const std::string& type);

    ~TextureAsset();

    inline GLuint getTextureId() const { return textureId_; }

private:
    inline TextureAsset(GLuint textureId) : textureId_(textureId) {}
    GLuint textureId_;
};

#endif //ANDROIDGLINVESTIGATIONS_TEXTUREASSET_H
