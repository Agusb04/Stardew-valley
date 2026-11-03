#ifndef LOBBY_SCREEN_H
#define LOBBY_SCREEN_H

#include "ui/screens/BaseScreen.h"

class LobbyScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit LobbyScreen(QWidget* parent = nullptr);
    ~LobbyScreen() override = default;

private slots:
    void joinGame();
    void goBack();
};

#endif  // LOBBY_SCREEN_H
