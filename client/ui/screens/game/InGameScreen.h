#ifndef IN_GAME_SCREEN_H
#define IN_GAME_SCREEN_H

#include <QLabel>
#include <QString>

#include "ui/screens/BaseScreen.h"

// Pantalla provisoria mientras no exista la vista de juego (SDL2): muestra el
// estado de la partida a partir de los snapshots del servidor.
class InGameScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit InGameScreen(QWidget* parent = nullptr);
    ~InGameScreen() override = default;

    void setStatus(const QString& text);

private:
    QLabel* statusLabel;
};

#endif  // IN_GAME_SCREEN_H
