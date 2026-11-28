#ifndef BASESCREEN_H
#define BASESCREEN_H

#include <QColor>
#include <QHBoxLayout>
#include <QPixmap>
#include <QVBoxLayout>
#include <QWidget>

#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteUtils.h"

enum class ScreenType {
    Connect,
    MainMenu,
    Lobby,
    CreateGame,
    Settings,
    InGame,
    ResumeGame,
    Victory
};

class AudioManager;

class BaseScreen: public QWidget {
    Q_OBJECT

public:
    explicit BaseScreen(QWidget* parent = nullptr, AudioManager* audioManager = nullptr);
    virtual ~BaseScreen() = default;

    virtual void onEnter() {}
    virtual void onExit() {}

signals:
    void requestScreenChange(ScreenType nextScreen);
    void requestExitApp();

protected:
    void setBackgroundImage(const QString& imagePath);
    void setBackgroundPixmap(const QPixmap& pixmap);

    // Carga imágenes aplicando Color Key delegando a SpriteUtils
    static QPixmap loadTransparentPixmap(const QString& path, QColor keyColor = Qt::black) {
        return SpriteUtils::loadTransparentPixmap(path, keyColor);
    }

    // Helper para instanciar el botón "Volver" común recortado
    SpriteButton* createBackButton(ScreenType targetScreen = ScreenType::MainMenu);

    // Helper para agregar la barra inferior con botón volver directamente al layout principal
    void addBackButtonToLayout(QBoxLayout* parentLayout,
                               ScreenType targetScreen = ScreenType::MainMenu);

    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void playUiClick();
    void positionBackButton();

private:
    QPixmap backgroundPixmap;
    AudioManager* audioManager = nullptr;
    SpriteButton* backButton = nullptr;
};

#endif  // BASESCREEN_H
