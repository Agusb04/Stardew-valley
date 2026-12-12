#include "ui/screens/MainWindow.h"

#include <QFrame>
#include <QGuiApplication>
#include <QScreen>
#include <QScrollArea>
#include <QStackedWidget>
#include <algorithm>
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "client/audio/AmbientMusicSelector.h"
#include "client/audio/AudioManager.h"
#include "common/constants/model/CharacterAppearance.h"
#include "common/constants/model/MapZone.h"
#include "settings/ClientSettings.h"
#include "ui/controllers/GameplayCommandRouter.h"
#include "ui/controllers/LobbyResponseHandler.h"
#include "ui/screens/connect/ConnectScreen.h"
#include "ui/screens/createGame/CharacterCreationScreen.h"
#include "ui/screens/game/InGameScreen.h"
#include "ui/screens/lobby/LobbyScreen.h"
#include "ui/screens/menu/MainMenuScreen.h"
#include "ui/screens/resume/ResumeGameScreen.h"
#include "ui/screens/settings/SettingsScreen.h"
#include "ui/screens/victory/VictoryScreen.h"
#include "ui/widgets/LobbyPopup.h"

namespace MainWindowConstants {
CharacterAppearance toAppearance(const CharacterConfig& config) {
    return CharacterAppearance{
            static_cast<uint8_t>(config.skinIndex),      static_cast<uint8_t>(config.hairIndex),
            static_cast<uint8_t>(config.hairColorIndex), static_cast<uint8_t>(config.shirtIndex),
            static_cast<uint8_t>(config.pantsIndex),     static_cast<uint8_t>(config.hatIndex),
            static_cast<uint8_t>(config.accessoryIndex)};
}

}  // namespace MainWindowConstants


MainWindow::MainWindow(AudioManager& audioManager, QWidget* parent):
        QMainWindow(parent), audioManager(audioManager), stackedWidget(new QStackedWidget(this)) {
    setWindowTitle("Stardew Valley - Lobby");

    stackedWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCentralWidget(stackedWidget);
    stackedWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    // Tamaño mínimo razonable de ventana. Las pantallas de menú se muestran dentro de un
    // QScrollArea, así que su contenido no puede forzar una ventana más grande que esto.
    setMinimumSize(960, 540);
    // Sin frameless: showFullScreen() ya quita las decoraciones
    setWindowFlags(Qt::Window);

    connectScreen = new ConnectScreen(this);
    lobbyScreen = new LobbyScreen(audioManager, this);
    resumeScreen = new ResumeGameScreen(this);
    inGameScreen = new InGameScreen(this);
    characterScreen = new CharacterCreationScreen(audioManager, this);
    settingsScreen = new SettingsScreen(audioManager, this);
    victoryScreen = new VictoryScreen(audioManager, this);
    gameplayRouter = new GameplayCommandRouter(audioManager, inGameScreen, this);

    LobbyResponseHandler::Context lobbyContext;
    lobbyContext.resumeScreen = resumeScreen;
    lobbyContext.inGameScreen = inGameScreen;
    lobbyContext.audioManager = &audioManager;
    lobbyContext.dialogParent = this;
    lobbyContext.pendingInviteCode = &pendingInviteCode;
    lobbyContext.pendingPlayerName = &pendingPlayerName;
    lobbyContext.pendingAppearance = &pendingAppearance_;
    lobbyContext.gameIsMultiplayer = &gameIsMultiplayer;
    lobbyContext.gameIsOwner = &gameIsOwner;
    lobbyContext.enterGame = [this](const QString& playerName, const QString& description,
                                    const QString& token, std::optional<uint16_t> playerId) {
        this->enterGame(playerName, description, token, playerId);
    };
    lobbyResponseHandler = new LobbyResponseHandler(lobbyContext, this);

    registerScreen(ScreenType::Connect, connectScreen);
    registerScreen(ScreenType::MainMenu, new MainMenuScreen(audioManager, this));
    registerScreen(ScreenType::Lobby, lobbyScreen);
    registerScreen(ScreenType::ResumeGame, resumeScreen);
    registerScreen(ScreenType::Settings, settingsScreen);
    registerScreen(ScreenType::CreateGame, characterScreen);
    registerScreen(ScreenType::InGame, inGameScreen);
    registerScreen(ScreenType::Victory, victoryScreen);

    connect(connectScreen, &ConnectScreen::connectRequested, this, &MainWindow::onConnectRequested);

    // Las conexiones que usan el servidor se arman recién cuando ConnectScreen entrega IP y puerto.
    connect(this, &MainWindow::connectionReady, this, [this]() {
        gameplayRouter->wire(connection.get());
        connect(characterScreen, &CharacterCreationScreen::characterCreated, this,
                &MainWindow::onCharacterCreated);
        connect(characterScreen, &CharacterCreationScreen::tributeMusicChanged, this,
                [this](bool indio) {
                    if (!inGame) {
                        this->audioManager.playMusic(indio ? MusicTrack::STARTUP_INDIO :
                                                             MusicTrack::STARTUP);
                    }
                });
        connect(resumeScreen, &ResumeGameScreen::refreshRequested, connection.get(),
                &ServerConnection::listSavedGames);
        connect(resumeScreen, &ResumeGameScreen::resumeRequested, this,
                &MainWindow::onResumeRequested);
        connect(settingsScreen, &SettingsScreen::fullscreenToggled, this,
                &MainWindow::onFullscreenToggled);
        connect(lobbyScreen, &LobbyScreen::joinRequested, this, &MainWindow::onJoinRequested);
        connect(connection.get(), &ServerConnection::lobbyResponse, this,
                &MainWindow::onLobbyResponse);
        connect(connection.get(), &ServerConnection::snapshotReceived, this,
                &MainWindow::onSnapshotReceived);
        connect(connection.get(), &ServerConnection::connectionLost, this,
                &MainWindow::onConnectionLost);
        connect(inGameScreen, &InGameScreen::fullscreenToggled, this,
                &MainWindow::onFullscreenToggled);
        connect(inGameScreen, &InGameScreen::exitRequested, this, &MainWindow::onExitToMenu);
        connect(inGameScreen, &InGameScreen::leaveRequested, this, &MainWindow::onLeaveGame);
        connect(inGameScreen, &InGameScreen::gameWon, this, &MainWindow::onGameWon);
    });

    onChangeScreenRequested(ScreenType::Connect);
}

void MainWindow::onConnectRequested(const QString& host, const QString& port) {
    if (connection != nullptr) {
        return;
    }
    try {
        connection = std::make_unique<ServerConnection>(host.toStdString(), port.toStdString());
    } catch (const std::exception& error) {
        connectScreen->showError(
                QString("No se pudo conectar a %1:%2. ¿Está el servidor levantado?\n%3")
                        .arg(host, port, QString::fromLocal8Bit(error.what())));
        return;
    }

    ClientSettings::rememberServer(host, port);
    audioManager.playUiClick();
    emit connectionReady();
    onChangeScreenRequested(ScreenType::MainMenu);
}

void MainWindow::registerScreen(ScreenType type, BaseScreen* screen) {
    screens[type] = screen;

    QWidget* page = screen;
    // El juego dibuja con SDL y escala solo. Las pantallas de menú tienen tamaños fijos grandes;
    // si se agregan directo al stack, su minimumSize fuerza el tamaño mínimo de toda la ventana.
    // Poniéndolas en un QScrollArea la ventana puede achicarse y aparece scroll cuando hace falta.
    if (type != ScreenType::InGame) {
        auto* scroll = new QScrollArea(this);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        scroll->setStyleSheet("QScrollArea { background: #000000; border: none; }");
        scroll->viewport()->setStyleSheet("background: #000000;");
        scroll->setWidget(screen);
        page = scroll;
    }
    pageWidgets[type] = page;
    stackedWidget->addWidget(page);

    // Conectar las señales de BaseScreen con los slots del gestor
    connect(screen, &BaseScreen::requestScreenChange, this, &MainWindow::onChangeScreenRequested);
    connect(screen, &BaseScreen::requestExitApp, this, &MainWindow::onExitAppRequested);
}

void MainWindow::onChangeScreenRequested(ScreenType nextScreen) {
    if (!screens.contains(nextScreen)) {
        return;
    }

    // Si salimos de la pantalla de customización sin confirmar, resetear el modo join
    BaseScreen* current = nullptr;
    QWidget* currentPage = stackedWidget->currentWidget();
    if (auto* scroll = qobject_cast<QScrollArea*>(currentPage)) {
        current = qobject_cast<BaseScreen*>(scroll->widget());
    } else {
        current = qobject_cast<BaseScreen*>(currentPage);
    }
    if (current == screens[ScreenType::CreateGame] && nextScreen != ScreenType::CreateGame) {
        joiningGame = false;
    }

    // Hook al salir de la pantalla actual (p. ej. pausar música o limpiar timers)
    if (current) {
        current->onExit();
    }

    // La música de menú arranca recién cuando se entra al MainMenu, no al iniciar el cliente.
    if (nextScreen == ScreenType::MainMenu) {
        audioManager.playMusic(MusicTrack::STARTUP);
    }

    // Configurar modo de la pantalla de customización
    if (nextScreen == ScreenType::CreateGame) {
        if (joiningGame) {
            characterScreen->setJoinMode(pendingPlayerName);
        } else {
            characterScreen->setCreateMode();
        }
    }

    // Cambiar la vista visible en el QStackedWidget
    BaseScreen* target = screens[nextScreen];
    stackedWidget->setCurrentWidget(pageWidgets.value(nextScreen, target));

    // Hook al entrar a la nueva pantalla (p. ej. recargar datos de la sala)
    target->onEnter();
}

void MainWindow::onExitAppRequested() { close(); }

void MainWindow::onCharacterCreated(const CharacterConfig& config, int maxPlayers, bool multiplayer,
                                    const QString& mapId, const QString& gameName,
                                    bool cheatsEnabled) {
    if (inGame)
        return;
    pendingPlayerName = config.name;
    const CharacterAppearance appearance = MainWindowConstants::toAppearance(config);
    pendingAppearance_ = appearance;

    if (joiningGame) {
        this->connection->joinGame(pendingInviteCode.toStdString(), config.name.toStdString(),
                                   sessionToken.toStdString(), appearance);
    } else {
        // El nombre es opcional: si lo dejan vacío se mantiene el nombre de siempre.
        const QString effectiveName =
                gameName.isEmpty() ? QString("Partida de %1").arg(config.name) : gameName;
        this->connection->createGame(effectiveName.toStdString(), config.name.toStdString(),
                                     static_cast<uint8_t>(multiplayer ? maxPlayers : 1), appearance,
                                     mapId.toStdString(), cheatsEnabled);
    }
    joiningGame = false;
}

void MainWindow::onJoinRequested(const QString& inviteCode, const QString& playerName) {
    if (inGame) {
        return;
    }
    pendingPlayerName = playerName;
    pendingInviteCode = inviteCode;
    gameIsMultiplayer = true;
    gameIsOwner = false;
    joiningGame = true;
    // Ir a la pantalla de customización antes de unirse
    onChangeScreenRequested(ScreenType::CreateGame);
}

void MainWindow::onResumeRequested(const QString& inviteCode, const QString& playerName,
                                   bool multiplayer) {
    if (inGame) {
        return;
    }
    pendingPlayerName = playerName;
    pendingInviteCode = inviteCode;
    gameIsMultiplayer = multiplayer;
    gameIsOwner = ClientSettings::isOwner(inviteCode);
    joiningGame = false;
    // Al retomar, la apariencia es la de la partida guardada
    if (const auto appearance = resumeScreen->selectedAppearance()) {
        pendingAppearance_ = *appearance;
    }
    const QString token = ClientSettings::sessionToken(inviteCode);
    this->connection->joinGame(inviteCode.toStdString(), playerName.toStdString(),
                               token.toStdString(), pendingAppearance_);
}

void MainWindow::onLobbyResponse(const LobbyResponseMsg& response) {
    lobbyResponseHandler->handle(response);
}


void MainWindow::enterGame(const QString& playerName, const QString& description,
                           const QString& token, std::optional<uint16_t> playerId) {
    audioManager.playUiClick();
    audioManager.stopMusic();
    ambientMusicTrack.reset();
    gameElapsed_.restart();
    victoryDay_ = 1;
    inGame = true;
    sessionToken = token;
    if (!pendingInviteCode.isEmpty()) {
        ClientSettings::setSessionToken(pendingInviteCode, token);
        ClientSettings::setOwner(pendingInviteCode, gameIsOwner);
        ClientSettings::setPlayerName(pendingInviteCode, playerName);
        ClientSettings::rememberGameCode(pendingInviteCode);
    }
    ownPlayerId = playerId;
    inGameScreen->reset();
    inGameScreen->setOwnPlayerId(playerId);
    inGameScreen->setAudioVolumes(audioManager.getSoundVolume(), audioManager.getMusicVolume());
    inGameScreen->setGameInfo(pendingInviteCode, gameIsMultiplayer, gameIsOwner);
    setWindowTitle(QString("Stardew Valley - %1 (%2)").arg(description, playerName));
    onChangeScreenRequested(ScreenType::InGame);
}

void MainWindow::onSnapshotReceived(const Snapshot& snapshot) {
    if (!inGame) {
        return;
    }

    victoryDay_ = snapshot.dayNumber;

    if (ownPlayerId.has_value()) {
        const auto playerIt =
                std::find_if(snapshot.players.begin(), snapshot.players.end(),
                             [this](const PlayerDTO& player) { return player.id == *ownPlayerId; });

        if (playerIt != snapshot.players.end()) {
            const MapZone zone = static_cast<MapZone>(playerIt->zone);
            const MusicTrack nextTrack = AmbientMusicSelector::select(zone, playerIt->appearance);

            if (!ambientMusicTrack.has_value() || *ambientMusicTrack != nextTrack) {
                ambientMusicTrack = nextTrack;
                audioManager.playMusic(nextTrack);
            }
        }
    }

    inGameScreen->updateSnapshot(snapshot);
}

void MainWindow::onConnectionLost(const QString& reason) {
    audioManager.playUiClick();
    LobbyPopup::critical(this, "Stardew Valley",
                         QString("Se perdió la conexión con el servidor: %1").arg(reason));
    close();
}
void MainWindow::endSession(bool clearInviteCode) {
    this->connection->quitGame();
    inGame = false;
    ownPlayerId.reset();
    ambientMusicTrack.reset();
    sessionToken.clear();
    if (clearInviteCode) {
        pendingInviteCode.clear();
    }
    gameIsMultiplayer = false;
    gameIsOwner = false;
    inGameScreen->reset();
}

void MainWindow::onLeaveGame() {
    endSession(false);
    audioManager.playMusic(MusicTrack::STARTUP);
    setWindowTitle("Stardew Valley - Lobby");
    onChangeScreenRequested(ScreenType::Lobby);
}

void MainWindow::onExitToMenu() {
    endSession(false);
    audioManager.playMusic(MusicTrack::STARTUP);
    setWindowTitle("Stardew Valley");
    onChangeScreenRequested(ScreenType::MainMenu);
}

void MainWindow::onGameWon() {
    if (!inGame) {
        return;
    }
    endSession(true);
    audioManager.stopMusic();
    audioManager.playMusic(MusicTrack::STARTUP);
    victoryScreen->setStats(victoryDay_, gameElapsed_.elapsed());
    setWindowTitle("Stardew Valley - ¡Victoria!");
    onChangeScreenRequested(ScreenType::Victory);
}

void MainWindow::onFullscreenToggled(bool fullscreen) {
    ClientSettings::setFullscreen(fullscreen);
    if (fullscreen) {
        showFullScreen();
    } else {
        setWindowState(windowState() & ~Qt::WindowFullScreen);
        showMaximized();
    }
    raise();
    activateWindow();
}
