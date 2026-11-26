#ifndef CONNECT_SCREEN_H
#define CONNECT_SCREEN_H
#pragma once

#include <QString>

#include "ui/screens/BaseScreen.h"

class QLabel;
class SpriteButton;
class SpriteLineEdit;

// Primera pantalla del cliente: pide la IP y el puerto del servidor antes de abrir el menú.
class ConnectScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit ConnectScreen(QWidget* parent = nullptr);

    void onEnter() override;
    void showError(const QString& message);

signals:
    void connectRequested(const QString& host, const QString& port);

private slots:
    void tryConnect();

private:
    SpriteLineEdit* hostInput = nullptr;
    SpriteLineEdit* portInput = nullptr;
    QLabel* errorLabel = nullptr;
};

#endif  // CONNECT_SCREEN_H
