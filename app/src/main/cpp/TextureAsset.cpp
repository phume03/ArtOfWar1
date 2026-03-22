#include <android/imagedecoder.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include "TextureAsset.h"
#include "AndroidOut.h"
#include "Utility.h"

std::shared_ptr<TextureAsset>
TextureAsset::loadAsset(AAssetManager *assetManager, const std::string &assetPath) {
    auto pAsset = AAssetManager_open(assetManager, assetPath.c_str(), AASSET_MODE_BUFFER);
    if (!pAsset) return nullptr;

    AImageDecoder *pDecoder = nullptr;
    AImageDecoder_createFromAAsset(pAsset, &pDecoder);
    AImageDecoder_setAndroidBitmapFormat(pDecoder, ANDROID_BITMAP_FORMAT_RGBA_8888);

    const AImageDecoderHeaderInfo *pHeader = AImageDecoder_getHeaderInfo(pDecoder);
    auto width = AImageDecoderHeaderInfo_getWidth(pHeader);
    auto height = AImageDecoderHeaderInfo_getHeight(pHeader);
    auto stride = AImageDecoder_getMinimumStride(pDecoder);

    std::vector<uint8_t> data(height * stride);
    AImageDecoder_decodeImage(pDecoder, data.data(), stride, data.size());

    GLuint textureId;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    AImageDecoder_delete(pDecoder);
    AAsset_close(pAsset);

    return std::shared_ptr<TextureAsset>(new TextureAsset(textureId));
}

std::shared_ptr<TextureAsset>
TextureAsset::generateProcedural(int width, int height, const std::string& type) {
    std::vector<uint8_t> data(width * height * 4, 0);

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 4;
            float dx = (float)x / width - 0.5f;
            float dy = (float)y / height - 0.5f;
            float dist = std::sqrt(dx*dx + dy*dy);

            if (type == "INFANTRY") {
                // Glowy Diamond Shape
                if (std::abs(dx) + std::abs(dy) < 0.3f) {
                    data[idx] = 255; data[idx+1] = 255; data[idx+2] = 255; data[idx+3] = 255;
                } else if (std::abs(dx) + std::abs(dy) < 0.45f) {
                    data[idx] = 0; data[idx+1] = 200; data[idx+2] = 255; data[idx+3] = 150;
                }
            } else if (type == "TANK") {
                // Armored Rectangular Look
                if (std::abs(dx) < 0.4f && std::abs(dy) < 0.3f) {
                    data[idx] = 100; data[idx+1] = 100; data[idx+2] = 100; data[idx+3] = 255;
                    if (std::abs(dx) > 0.35f || std::abs(dy) > 0.25f) { // Edge glow
                        data[idx] = 255; data[idx+1] = 255; data[idx+2] = 255;
                    }
                }
            } else if (type == "BUILDING") {
                // Grid/Base Plate
                if (std::abs(dx) < 0.45f && std::abs(dy) < 0.45f) {
                    data[idx] = 50; data[idx+1] = 50; data[idx+2] = 50; data[idx+3] = 255;
                    if ((int)(x/8)%2 == 0 || (int)(y/8)%2 == 0) { // Tech Grid lines
                        data[idx] = 80; data[idx+1] = 80; data[idx+2] = 120;
                    }
                }
            }
        }
    }

    GLuint textureId;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    return std::shared_ptr<TextureAsset>(new TextureAsset(textureId));
}

TextureAsset::~TextureAsset() {
    if (textureId_ != 0) {
        glDeleteTextures(1, &textureId_);
        textureId_ = 0;
    }
}
