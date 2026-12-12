#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QElapsedTimer>
#include <QMainWindow>
#include <QMap>
#include <QString>
#include <cstdint>
#include <memory>
#include <optional>

#include "client/audio/AudioManager.h"
#include "client/ui/controllers/ServerConnection.h"
#include "render/character/CharacterConfig.h"
#include "ui/screens/BaseScreen.h"
#include "ui/screens/createGame/CharacterCreationScreen.h"

class ConnectScreen;
class QStackedWidget;
class LobbyScreen;
class ResumeGameScreen;
class InGameScreen;
class GameplayCommandRouter;
class LobbyResponseHandler;
class SettingsScreen;
class VictoryScreen;

class MainWindow: public QMainWindow {
    Q_OBJECT

public slots:
    // Crea la conexión con los datos ingresados en ConnectScreen y abre el menú principal.
    void onConnectRequested(const QString& host, const QString& port);

public:
    explicit MainWindow(AudioManager& audioManager, QWidget* parent = nullptr);

signals:
    void connectionReady();

private slots:
    void onChangeScreenRequested(ScreenType nextScreen);
    void onExitAppRequested();
    void onCharacterCreated(const CharacterConfig& config, int maxPlayers, bool multiplayer,
                            const QString& mapId, const QString& gameName, bool cheatsEnabled);
    void onJoinRequested(const QString& inviteCode, const QString& playerName);
    void onResumeRequested(const QString& inviteCode, const QString& playerName, bool multiplayer);
    void onLobbyResponse(const LobbyResponseMsg& response);
    void onSnapshotReceived(const Snapshot& snapshot);
    void onConnectionLost(const QString& reason);
    void onLeaveGame();
    void onExitToMenu();
    void onGameWon();
    void onFullscreenToggled(bool fullscreen);

private:
    void registerScreen(ScreenType type, BaseScreen* screen);
    void enterGame(const QString& playerName, const QString& description, const QString& token,
                   std::optional<uint16_t> playerId);
    void endSession(bool clearInviteCode);

    std::unique_ptr<ServerConnection> connection;
    AudioManager& audioManager;
    QStackedWidget* stackedWidget;
    QMap<ScreenType, BaseScreen*> screens;
    // Página real agregada al QStackedWidget para cada pantalla. Las pantallas de menú van dentro
    // de un QScrollArea para que su tamaño mínimo no impida achicar la ventana.
    QMap<ScreenType, QWidget*> pageWidgets;
    ConnectScreen* connectScreen = nullptr;
    LobbyScreen* lobbyScreen = nullptr;
    ResumeGameScreen* resumeScreen = nullptr;
    InGameScreen* inGameScreen = nullptr;
    GameplayCommandRouter* gameplayRouter = nullptr;
    LobbyResponseHandler* lobbyResponseHandler = nullptr;
    SettingsScreen* settingsScreen = nullptr;
    CharacterCreationScreen* characterScreen = nullptr;
    VictoryScreen* victoryScreen = nullptr;
    QString pendingPlayerName;
    CharacterAppearance pendingAppearance_;
    QString pendingInviteCode;
    QString sessionToken;  // para reconectarse a la partida actual
    std::optional<uint16_t> ownPlayerId;
    bool inGame = false;
    bool joiningGame = false;
    bool gameIsMultiplayer = false;
    bool gameIsOwner = false;
    QElapsedTimer gameElapsed_;
    uint16_t victoryDay_ = 1;
    std::optional<MusicTrack> ambientMusicTrack;
};

#endif  // MAIN_WINDOW_H
