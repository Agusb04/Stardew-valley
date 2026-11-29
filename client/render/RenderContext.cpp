#include "render/RenderContext.h"

#include <SDL.h>

#include <memory>

#include "TextureCache.h"
#include "common/constants/ui/UIConstants.h"

bool RenderContext::initialize(WId nativeId, int width, int height, double dpr, QString* error) {
    if (renderer_ != nullptr) {
        return true;
    }
    try {
        sdl_ = std::make_unique<SDL2pp::SDL>(SDL_INIT_VIDEO);
        SDL_Window* raw = SDL_CreateWindowFrom(reinterpret_cast<void*>(nativeId));
        if (raw == nullptr) {
            throw SDL2pp::Exception("SDL_CreateWindowFrom");
        }
        window_ = std::make_unique<SDL2pp::Window>(raw);
        try {
            renderer_ = std::make_unique<SDL2pp::Renderer>(*window_, -1, SDL_RENDERER_ACCELERATED);
        } catch (const SDL2pp::Exception&) {
            renderer_ = std::make_unique<SDL2pp::Renderer>(*window_, -1, SDL_RENDERER_SOFTWARE);
        }
        const QImage alert = QImage(UIPaths::Hud::EXPRESSION_ALERTED)
                                     .scaled(16, 16, Qt::KeepAspectRatio, Qt::FastTransformation);
        alertTexture_ = textureFromImage(*renderer_, alert);
    } catch (const SDL2pp::Exception& e) {
        shutdown();
        if (error != nullptr) {
            *error = QString("SDL: %1 (%2)")
                             .arg(QString::fromStdString(e.GetSDLFunction()),
                                  QString::fromStdString(e.GetSDLError()));
        }
        return false;
    }
    if (width > 0 && height > 0) {
        resize(width, height, dpr);
    }
    return true;
}

void RenderContext::resize(int width, int height, double dpr) {
    if (window_ == nullptr) {
        return;
    }
    const SDL2pp::Point target(static_cast<int>(width * dpr), static_cast<int>(height * dpr));
    if (target.x <= 0 || target.y <= 0) {
        return;
    }
    if (window_->GetSize() != target) {
        window_->SetSize(target);
    }
}

void RenderContext::pumpEvents() const { SDL_PumpEvents(); }

void RenderContext::shutdown() {
    alertTexture_.reset();
    renderer_.reset();
    window_.reset();
    sdl_.reset();
}
