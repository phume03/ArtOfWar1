#ifndef ANDROIDGLINVESTIGATIONS_RENDERER_H
#define ANDROIDGLINVESTIGATIONS_RENDERER_H

#include <EGL/egl.h>
#include <memory>
#include <vector>
#include <map>

#include "Model.h"
#include "Shader.h"
#include "GameController.h"

struct android_app;

struct VisualEffect {
    Vector3 start;
    Vector3 end;
    float timer;
    float duration;
    bool isLaser;
};

class Renderer {
public:
    inline Renderer(android_app *pApp) :
            app_(pApp),
            display_(EGL_NO_DISPLAY),
            surface_(EGL_NO_SURFACE),
            context_(EGL_NO_CONTEXT),
            width_(0),
            height_(0),
            shaderNeedsNewProjectionMatrix_(true) {
        initRenderer();
        gameController_ = std::make_unique<GameController>();
    }

    virtual ~Renderer();

    void handleInput();
    void render();
    void update(float deltaTime);

private:
    void initRenderer();
    void updateRenderArea();
    void createModels();

    // UI Rendering
    void renderUI();
    void renderMinimap();
    void renderResources();

    android_app *app_;
    EGLDisplay display_;
    EGLSurface surface_;
    EGLContext context_;
    EGLint width_;
    EGLint height_;

    bool shaderNeedsNewProjectionMatrix_;

    std::unique_ptr<Shader> shader_;
    std::map<UnitType, int> unitModelMap_;
    std::map<BuildingType, int> buildingModelMap_;
    std::vector<Model> models_;

    std::vector<VisualEffect> effects_;
    std::unique_ptr<GameController> gameController_;
};

#endif //ANDROIDGLINVESTIGATIONS_RENDERER_H
