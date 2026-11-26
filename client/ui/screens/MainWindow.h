#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QMap>
#include <QString>
#include <cstdint>
#include <optional>

#include "client/network/ServerConnection.h"
#include "ui/screens/BaseScreen.h"
#include "ui/screens/joinGame/CharacterConfig.h"
#include "ui/screens/joinGame/CharacterCreationScreen.h"

class AudioManager;
enum class MusicTrack;
class QStackedWidget;
class LobbyScreen;
class ResumeGameScreen;
class InGameScreen;
class SettingsScreen;

class MainWindow: public QMainWindow {
    Q_OBJECT

public:
    // La conexión debe vivir más que la ventana.
    explicit MainWindow(ServerConnection& connection, AudioManager& audioManager,
                        QWidget* parent = nullptr);

    // Centra la ventana en el área disponible del monitor principal.
    void centerOnScreen();

private slots:
    void onChangeScreenRequested(ScreenType nextScreen);
    void onExitAppRequested();
    void onCharacterCreated(const CharacterConfig& config, int maxPlayers, bool multiplayer,
                            const QString& mapId);
    void onJoinRequested(const QString& inviteCode, const QString& playerName);
    void onResumeRequested(const QString& inviteCode, const QString& playerName, bool multiplayer);
    void onLobbyResponse(const LobbyResponseMsg& response);
    void onSnapshotReceived(const Snapshot& snapshot);
    void onConnectionLost(const QString& reason);
    void onLeaveGame();
    void onExitToMenu();
    void onFullscreenToggled(bool fullscreen);

private:
    void registerScreen(ScreenType type, BaseScreen* screen);
    void enterGame(const QString& playerName, const QString& description, const QString& token,
                   std::optional<uint16_t> playerId);

    ServerConnection& connection;
    AudioManager& audioManager;
    QStackedWidget* stackedWidget;
    QMap<ScreenType, BaseScreen*> screens;
    LobbyScreen* lobbyScreen = nullptr;
    ResumeGameScreen* resumeScreen = nullptr;
    InGameScreen* inGameScreen = nullptr;
    SettingsScreen* settingsScreen = nullptr;
    CharacterCreationScreen* characterScreen = nullptr;
    QString pendingPlayerName;
    QString pendingInviteCode;
    QString sessionToken;  // para reconectarse a la partida actual
    std::optional<uint16_t> ownPlayerId;
    bool inGame = false;
    bool joiningGame = false;
    bool gameIsMultiplayer = false;
    bool gameIsOwner = false;
    std::optional<MusicTrack> ambientMusicTrack;
};

#endif  // MAIN_WINDOW_H
