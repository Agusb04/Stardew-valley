#ifndef RENDER_CONTEXT_H
#define RENDER_CONTEXT_H

#include <QWidget>
#include <memory>

class QString;

namespace SDL2pp {
class SDL;
class Window;
class Renderer;
class Texture;
}  // namespace SDL2pp

// Dueño RAII de los recursos SDL crudos: SDL, ventana nativa, renderer y textura de alerta.
// No sabe nada del juego: sólo inicializa, redimensiona y libera.
class RenderContext {
public:
    bool initialize(WId nativeId, int width, int height, double dpr, QString* error);
    bool ready() const { return renderer_ != nullptr; }
    void resize(int width, int height, double dpr);
    void pumpEvents() const;
    SDL2pp::Renderer* renderer() const { return renderer_.get(); }
    SDL2pp::Texture* alertTexture() const { return alertTexture_.get(); }
    void shutdown();

private:
    std::unique_ptr<SDL2pp::SDL> sdl_;
    std::unique_ptr<SDL2pp::Window> window_;
    std::unique_ptr<SDL2pp::Renderer> renderer_;
    std::unique_ptr<SDL2pp::Texture> alertTexture_;
};

#endif  // RENDER_CONTEXT_H
