#ifndef LOBBY_SCREEN_H
#define LOBBY_SCREEN_H

#include <QString>
#include <vector>

#include "common/constants/lobby/GameInfo.h"
#include "ui/screens/BaseScreen.h"

class AudioManager;
class QListWidget;
class QPushButton;
class SpriteLineEdit;
class SpriteButton;

class LobbyScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit LobbyScreen(AudioManager& audioManager, QWidget* parent = nullptr);
    ~LobbyScreen() override = default;

    void onEnter() override;

    // Reemplaza el listado de partidas mostrado.
    void setGames(const std::vector<GameInfo>& games);

signals:
    void refreshRequested();
    void joinRequested(const QString& inviteCode, const QString& playerName);

private slots:
    void joinGame();

private:
    SpriteLineEdit* nameInput;
    SpriteLineEdit* codeInput;
    SpriteButton* joinButton;
    QPushButton* refreshButton;
    QListWidget* gamesList;
};

#endif  // LOBBY_SCREEN_H
