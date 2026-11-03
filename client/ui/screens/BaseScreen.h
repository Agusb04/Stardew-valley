#ifndef BASESCREEN_H
#define BASESCREEN_H

#include <QColor>
#include <QHBoxLayout>
#include <QPixmap>
#include <QVBoxLayout>
#include <QWidget>
enum class ScreenType { MainMenu, Lobby, CreateGame, Settings };
#include "ui/screens/buttons/SpriteButton.h"

class BaseScreen: public QWidget {
    Q_OBJECT

public:
    explicit BaseScreen(QWidget* parent = nullptr);
    virtual ~BaseScreen() = default;

    virtual void onEnter() {}
    virtual void onExit() {}

signals:
    void requestScreenChange(ScreenType nextScreen);
    void requestExitApp();

protected:
    void setBackgroundImage(const QString& imagePath);
    void setBackgroundPixmap(const QPixmap& pixmap);

    // Carga imágenes aplicando Color Key (haciendo transparente el fondo negro)
    static QPixmap loadTransparentPixmap(const QString& path, QColor keyColor = Qt::black);

    // Helper para instanciar el botón "Volver" común recortado
    SpriteButton* createBackButton(ScreenType targetScreen = ScreenType::MainMenu);

    void paintEvent(QPaintEvent* event) override;

private:
    QPixmap backgroundPixmap;
};

#endif  // BASESCREEN_H
