#include "Renderer.h"
#include <game-activity/native_app_glue/android_native_app_glue.h>
#include <GLES3/gl3.h>
#include <memory>
#include <vector>
#include <android/imagedecoder.h>
#include <algorithm>

#include "AndroidOut.h"
#include "Shader.h"
#include "Utility.h"
#include "TextureAsset.h"

#define DARK_SCI_FI 0.05f, 0.05f, 0.1f, 1.0f

static const char *vertexSource = R"vertex(#version 300 es
in vec3 inPosition;
in vec2 inUV;
out vec2 fragUV;
uniform mat4 uProjection;
uniform vec3 uOffset;
uniform float uScale;
void main() {
    fragUV = inUV;
    gl_Position = uProjection * vec4(inPosition * uScale + uOffset, 1.0);
}
)vertex";

static const char *fragmentSource = R"fragment(#version 300 es
precision mediump float;
in vec2 fragUV;
uniform sampler2D uTexture;
uniform vec4 uColor;
uniform bool uUseTexture;
out vec4 outColor;
void main() {
    if (uUseTexture) {
        vec4 texColor = texture(uTexture, fragUV);
        outColor = texColor * uColor;
    } else {
        outColor = uColor;
    }
}
)fragment";

static constexpr float kProjectionHalfHeight = 12.f;
static constexpr float kProjectionNearPlane = -1.f;
static constexpr float kProjectionFarPlane = 1.f;

Renderer::~Renderer() {
    if (display_ != EGL_NO_DISPLAY) {
        eglMakeCurrent(display_, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (context_ != EGL_NO_CONTEXT) {
            eglDestroyContext(display_, context_);
            context_ = EGL_NO_CONTEXT;
        }
        if (surface_ != EGL_NO_SURFACE) {
            eglDestroySurface(display_, surface_);
            surface_ = EGL_NO_SURFACE;
        }
        eglTerminate(display_);
        display_ = EGL_NO_DISPLAY;
    }
}

void Renderer::update(float deltaTime) {
    if (gameController_) {
        gameController_->update(deltaTime);
        for (auto it = effects_.begin(); it != effects_.end();) {
            it->timer += deltaTime;
            if (it->timer >= it->duration) it = effects_.erase(it);
            else ++it;
        }
    }
}

void Renderer::render() {
    updateRenderArea();

    if (shaderNeedsNewProjectionMatrix_) {
        float projectionMatrix[16] = {0};
        Utility::buildOrthographicMatrix(
                projectionMatrix,
                kProjectionHalfHeight,
                float(width_) / height_,
                kProjectionNearPlane,
                kProjectionFarPlane);
        shader_->setProjectionMatrix(projectionMatrix);
        shaderNeedsNewProjectionMatrix_ = false;
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (gameController_) {
        GLint offsetLoc = glGetUniformLocation(shader_->getProgram(), "uOffset");
        GLint colorLoc = glGetUniformLocation(shader_->getProgram(), "uColor");
        GLint scaleLoc = glGetUniformLocation(shader_->getProgram(), "uScale");
        GLint useTexLoc = glGetUniformLocation(shader_->getProgram(), "uUseTexture");

        auto renderEntity = [&](const std::shared_ptr<Entity>& entity) {
            Vector3 pos = entity->getPosition();

            // Fog of War Check
            bool visible = gameController_->isVisible(pos.x, pos.y);
            if (!visible && entity->getFaction() != Faction::CONFEDERATION) return;

            // Health Bar
            float hpRatio = entity->getHealth() / entity->getMaxHealth();
            glUniform4f(colorLoc, 1.0f - hpRatio, hpRatio, 0.0f, 1.0f);
            glUniform3f(offsetLoc, pos.x, pos.y + 0.8f, pos.z);
            glUniform1f(scaleLoc, hpRatio * 0.6f);
            glUniform1i(useTexLoc, 0);
            shader_->drawModel(models_[0]);

            // Sprite
            int modelIdx = 0;
            float scale = 1.0f;
            if (auto unit = std::dynamic_pointer_cast<Unit>(entity)) {
                modelIdx = unitModelMap_[unit->getType()];
                scale = (unit->getType() == UnitType::TANK) ? 1.3f : 0.9f;
            } else if (auto bld = std::dynamic_pointer_cast<Building>(entity)) {
                modelIdx = buildingModelMap_[bld->getType()];
                scale = (bld->getType() == BuildingType::HEADQUARTERS) ? 2.5f : 1.8f;
            }

            glUniform3f(offsetLoc, pos.x, pos.y, pos.z);
            glUniform1f(scaleLoc, scale);
            glUniform1i(useTexLoc, 1);
            if (entity->getFaction() == Faction::CONFEDERATION) glUniform4f(colorLoc, 0.5f, 0.8f, 1.0f, 1.0f);
            else glUniform4f(colorLoc, 1.0f, 0.4f, 0.4f, 1.0f);
            shader_->drawModel(models_[modelIdx]);

            // Combat Effects
            if (auto unit = std::dynamic_pointer_cast<Unit>(entity)) {
                if (unit->getTargetEntity() && unit->getTargetEntity()->isAlive()) {
                    Vector3 tPos = unit->getTargetEntity()->getPosition();
                    float dx = tPos.x - pos.x, dy = tPos.y - pos.y;
                    if (sqrt(dx*dx + dy*dy) < 6.0f) {
                        glUniform1i(useTexLoc, 0);
                        if (unit->getType() == UnitType::INFANTRY) {
                            glUniform4f(colorLoc, 0.0f, 1.0f, 1.0f, 0.5f);
                            for (float t = 0; t < 1.0f; t += 0.05f) {
                                glUniform3f(offsetLoc, pos.x + dx*t, pos.y + dy*t, pos.z);
                                glUniform1f(scaleLoc, 0.05f);
                                shader_->drawModel(models_[0]);
                            }
                        } else {
                            glUniform4f(colorLoc, 1.0f, 0.6f, 0.0f, 0.8f);
                            float t = (float)((int)(gameController_->getAiTimer() * 10) % 10) / 10.0f;
                            glUniform3f(offsetLoc, pos.x + dx*t, pos.y + dy*t, pos.z);
                            glUniform1f(scaleLoc, 0.2f);
                            shader_->drawModel(models_[0]);
                        }
                    }
                }
            }
        };

        // Render World
        for (const auto& unit : gameController_->getLocalPlayer()->getUnits()) renderEntity(unit);
        for (const auto& bld : gameController_->getLocalPlayer()->getBuildings()) renderEntity(bld);
        for (const auto& player : gameController_->getOtherPlayers()) {
            for (const auto& unit : player->getUnits()) renderEntity(unit);
            for (const auto& bld : player->getBuildings()) renderEntity(bld);
        }

        // Fog Overlay
        glUniform1i(useTexLoc, 0);
        glUniform4f(colorLoc, 0.0f, 0.0f, 0.0f, 0.5f);
        for (int x = 0; x < 40; ++x) {
            for (int y = 0; y < 40; ++y) {
                float wx = (x / 40.0f) * 20.0f - 10.0f;
                float wy = (y / 40.0f) * 20.0f - 10.0f;
                if (!gameController_->isVisible(wx, wy)) {
                    glUniform3f(offsetLoc, wx, wy, 0.1f);
                    glUniform1f(scaleLoc, 0.5f);
                    shader_->drawModel(models_[0]);
                }
            }
        }

        renderUI();

        // Game Over Overlay
        if (gameController_->getGameState() != GameState::PLAYING) {
            glUniform1i(useTexLoc, 0);
            if (gameController_->getGameState() == GameState::VICTORY) glUniform4f(colorLoc, 0.0f, 1.0f, 0.0f, 0.5f);
            else glUniform4f(colorLoc, 1.0f, 0.0f, 0.0f, 0.5f);
            glUniform3f(offsetLoc, 0.0f, 0.0f, 0.0f);
            glUniform1f(scaleLoc, 10.0f);
            shader_->drawModel(models_[0]);
        }
    }

    eglSwapBuffers(display_, surface_);
}

void Renderer::renderUI() {
    renderResources();
    renderMinimap();

    // Construction Button
    GLint offsetLoc = glGetUniformLocation(shader_->getProgram(), "uOffset");
    GLint colorLoc = glGetUniformLocation(shader_->getProgram(), "uColor");
    GLint scaleLoc = glGetUniformLocation(shader_->getProgram(), "uScale");
    GLint useTexLoc = glGetUniformLocation(shader_->getProgram(), "uUseTexture");
    float aspect = (float)width_ / height_;
    glUniform1i(useTexLoc, 0);
    if (gameController_->isConstructionMode()) glUniform4f(colorLoc, 1.0f, 1.0f, 0.0f, 1.0f);
    else glUniform4f(colorLoc, 0.5f, 0.5f, 0.5f, 0.8f);
    glUniform3f(offsetLoc, -kProjectionHalfHeight * aspect + 1.5f, -kProjectionHalfHeight + 1.5f, 0.0f);
    glUniform1f(scaleLoc, 1.5f);
    shader_->drawModel(models_[0]);
}

void Renderer::renderResources() {
    GLint offsetLoc = glGetUniformLocation(shader_->getProgram(), "uOffset");
    GLint colorLoc = glGetUniformLocation(shader_->getProgram(), "uColor");
    GLint scaleLoc = glGetUniformLocation(shader_->getProgram(), "uScale");
    GLint useTexLoc = glGetUniformLocation(shader_->getProgram(), "uUseTexture");
    float aspect = (float)width_ / height_;
    glUniform1i(useTexLoc, 0);
    glUniform4f(colorLoc, 0.1f, 0.1f, 0.1f, 0.7f);
    glUniform3f(offsetLoc, -kProjectionHalfHeight * aspect + 2.0f, kProjectionHalfHeight - 1.0f, 0.0f);
    glUniform1f(scaleLoc, 3.0f);
    shader_->drawModel(models_[0]);
    glUniform4f(colorLoc, 1.0f, 0.8f, 0.0f, 1.0f);
    glUniform3f(offsetLoc, -kProjectionHalfHeight * aspect + 1.0f, kProjectionHalfHeight - 1.0f, 0.0f);
    glUniform1f(scaleLoc, 0.3f);
    shader_->drawModel(models_[0]);
}

void Renderer::renderMinimap() {
    GLint offsetLoc = glGetUniformLocation(shader_->getProgram(), "uOffset");
    GLint colorLoc = glGetUniformLocation(shader_->getProgram(), "uColor");
    GLint scaleLoc = glGetUniformLocation(shader_->getProgram(), "uScale");
    GLint useTexLoc = glGetUniformLocation(shader_->getProgram(), "uUseTexture");
    float aspect = (float)width_ / height_;
    float minimapSize = 3.0f;
    float minimapX = kProjectionHalfHeight * aspect - minimapSize - 1.0f;
    float minimapY = -kProjectionHalfHeight + minimapSize + 1.0f;
    glUniform1i(useTexLoc, 0);
    glUniform4f(colorLoc, 0.0f, 0.0f, 0.0f, 0.6f);
    glUniform3f(offsetLoc, minimapX, minimapY, 0.0f);
    glUniform1f(scaleLoc, minimapSize);
    shader_->drawModel(models_[0]);

    auto renderDot = [&](const std::shared_ptr<Entity>& e) {
        if (e->getFaction() != Faction::CONFEDERATION && !gameController_->isVisible(e->getPosition().x, e->getPosition().y)) return;
        Vector3 pos = e->getPosition();
        float dx = (pos.x / 20.0f) * minimapSize, dy = (pos.y / 20.0f) * minimapSize;
        glUniform3f(offsetLoc, minimapX + dx, minimapY + dy, 0.0f);
        glUniform1f(scaleLoc, 0.15f);
        if (e->getFaction() == Faction::CONFEDERATION) glUniform4f(colorLoc, 0.0f, 1.0f, 0.0f, 1.0f);
        else glUniform4f(colorLoc, 1.0f, 0.0f, 0.0f, 1.0f);
        shader_->drawModel(models_[0]);
    };
    for (const auto& u : gameController_->getLocalPlayer()->getUnits()) renderDot(u);
    for (const auto& b : gameController_->getLocalPlayer()->getBuildings()) renderDot(b);
    for (const auto& p : gameController_->getOtherPlayers()) {
        for (const auto& u : p->getUnits()) renderDot(u);
        for (const auto& b : p->getBuildings()) renderDot(b);
    }
}

void Renderer::initRenderer() {
    constexpr EGLint attribs[] = {
            EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
            EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
            EGL_BLUE_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_RED_SIZE, 8,
            EGL_DEPTH_SIZE, 24, EGL_NONE
    };
    auto display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(display, nullptr, nullptr);
    EGLint n; eglChooseConfig(display, attribs, nullptr, 0, &n);
    std::unique_ptr<EGLConfig[]> configs(new EGLConfig[n]);
    eglChooseConfig(display, attribs, configs.get(), n, &n);
    auto surface = eglCreateWindowSurface(display, configs[0], app_->window, nullptr);
    auto context = eglCreateContext(display, configs[0], nullptr, new EGLint[3]{EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE});
    eglMakeCurrent(display, surface, surface, context);
    display_ = display; surface_ = surface; context_ = context;
    shader_ = std::unique_ptr<Shader>(Shader::loadShader(vertexSource, fragmentSource, "inPosition", "inUV", "uProjection"));
    shader_->activate();
    glClearColor(DARK_SCI_FI); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    createModels();
}

void Renderer::updateRenderArea() {
    EGLint w, h; eglQuerySurface(display_, surface_, EGL_WIDTH, &w); eglQuerySurface(display_, surface_, EGL_HEIGHT, &h);
    if (w != width_ || h != height_) { width_ = w; height_ = h; glViewport(0, 0, w, h); shaderNeedsNewProjectionMatrix_ = true; }
}

void Renderer::createModels() {
    std::vector<Vertex> v = { Vertex(Vector3{0.5f, 0.5f, 0}, Vector2{0, 0}), Vertex(Vector3{-0.5f, 0.5f, 0}, Vector2{1, 0}), Vertex(Vector3{-0.5f, -0.5f, 0}, Vector2{1, 1}), Vertex(Vector3{0.5f, -0.5f, 0}, Vector2{0, 1}) };
    std::vector<Index> idx = { 0, 1, 2, 0, 2, 3 };
    auto tex = TextureAsset::loadAsset(app_->activity->assetManager, "android_robot.png");
    models_.emplace_back(v, idx, tex);
    unitModelMap_[UnitType::INFANTRY] = 0; unitModelMap_[UnitType::TANK] = 0; unitModelMap_[UnitType::AIRCRAFT] = 0;
    buildingModelMap_[BuildingType::HEADQUARTERS] = 0; buildingModelMap_[BuildingType::SUPPLY_CENTER] = 0;
}

void Renderer::handleInput() {
    auto *buf = android_app_swap_input_buffers(app_);
    if (!buf) return;
    for (auto i = 0; i < buf->motionEventsCount; i++) {
        auto &ev = buf->motionEvents[i];
        if ((ev.action & AMOTION_EVENT_ACTION_MASK) == AMOTION_EVENT_ACTION_DOWN) {
            auto &p = ev.pointers[0];
            float x = (GameActivityPointerAxes_getX(&p) / (float)width_ - 0.5f) * 2.0f * kProjectionHalfHeight * (float)width_ / height_;
            float y = -(GameActivityPointerAxes_getY(&p) / (float)height_ - 0.5f) * 2.0f * kProjectionHalfHeight;
            gameController_->handleTap(x, y);
        }
    }
    android_app_clear_motion_events(buf);
}
