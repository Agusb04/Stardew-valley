#ifndef LOBBY_POPUP_H
#define LOBBY_POPUP_H
#pragma once

#include <QDialog>
#include <QString>

class QLabel;
class QWidget;

// Diálogo modal compartido por todas las pantallas previas al juego: mismo marco de pergamino,
// mismos márgenes y mismo botón de cierre. No conoce el lobby ni el dominio: sólo muestra un
// mensaje. Cambiar el diseño acá lo cambia en todos los avisos.
class LobbyPopup: public QDialog {
    Q_OBJECT

public:
    enum class Tone { Info, Warning, Error };

    static void information(QWidget* parent, const QString& title, const QString& message);
    static void warning(QWidget* parent, const QString& title, const QString& message);
    static void critical(QWidget* parent, const QString& title, const QString& message);

private:
    LobbyPopup(Tone tone, QWidget* parent);

    static void show(Tone tone, QWidget* parent, const QString& title, const QString& message);

    QLabel* titleLabel = nullptr;
    QLabel* messageLabel = nullptr;
};

#endif  // LOBBY_POPUP_H
