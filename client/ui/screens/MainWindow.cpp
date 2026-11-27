#include "ui/screens/MainWindow.h"

#include <QGuiApplication>
#include <QMessageBox>
#include <QScreen>
#include <QSettings>
#include <QStackedWidget>
#include <QStringList>
#include <algorithm>
#include <exception>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "client/audio/AudioManager.h"
#include "common/constants/lobby/GameResultCode.h"
#include "common/constants/lobby/LobbyTexts.h"
#include "common/constants/model/CharacterAppearance.h"
#include "common/constants/model/MapZone.h"
#include "common/constants/model/Tools.h"
#include "ui/screens/connect/ConnectScreen.h"
#include "ui/screens/game/InGameScreen.h"
#include "ui/screens/joinGame/CharacterCreationScreen.h"
#include "ui/screens/lobby/LobbyScreen.h"
#include "ui/screens/menu/MainMenuScreen.h"
#include "ui/screens/resume/ResumeGameScreen.h"
#include "ui/screens/settings/SettingsScreen.h"
#include "ui/screens/victory/VictoryScreen.h"

namespace MainWindowConstants {
CharacterAppearance toAppearance(const CharacterConfig& config) {
    return CharacterAppearance{
            static_cast<uint8_t>(config.skinIndex),      static_cast<uint8_t>(config.hairIndex),
            static_cast<uint8_t>(config.hairColorIndex), static_cast<uint8_t>(config.shirtIndex),
            static_cast<uint8_t>(config.pantsIndex),     static_cast<uint8_t>(config.hatIndex),
            static_cast<uint8_t>(config.accessoryIndex)};
}

QStringList knownGameCodes() {
    QSettings settings("StardewValley", "TP");
    return settings.value("known_games").toStringList();
}

void rememberGameCode(const QString& code) {
    if (code.isEmpty()) {
        return;
    }
    QSettings settings("StardewValley", "TP");
    QStringList codes = knownGameCodes();
    if (!codes.contains(code)) {
        codes.append(code);
        settings.setValue("known_games", codes);
    }
}

QString describeError(GameResultCode code) {
    switch (code) {
        case GameResultCode::INVALID_MAP:
            return LobbyTexts::INVALID_MAP;
        case GameResultCode::GAME_NOT_FOUND:
            return LobbyTexts::GAME_NOT_FOUND;
        case GameResultCode::GAME_FULL:
            return LobbyTexts::GAME_FULL;
        case GameResultCode::PLAYER_NOT_FOUND:
            return LobbyTexts::PLAYER_NOT_FOUND;
        case GameResultCode::GAME_CREATION_FAILED:
            return LobbyTexts::GAME_CREATION_FAILED;
        case GameResultCode::INVALID_SESSION:
            return LobbyTexts::INVALID_SESSION;
        case GameResultCode::INVALID_INVITE_CODE:
            return LobbyTexts::INVALID_INVITE_CODE;
        case GameResultCode::INVALID_OPERATION:
        case GameResultCode::OK:
            break;
    }
    return LobbyTexts::INVALID_OPERATION;
}
}  // namespace MainWindowConstants


namespace {
bool isTownZone(MapZone zone) {
    switch (zone) {
        case MapZone::TOWN_MARKET:
        case MapZone::COMMUNITY_CENTER:
        case MapZone::PIERRE_LAND:
        case MapZone::CLINT_LAND:
        case MapZone::MARNIE_LAND:
        case MapZone::ROBIN_LAND:
        case MapZone::COMMUNITY_CENTER_LAND:
        case MapZone::DUNGEON_LAND:
        case MapZone::PIERRE_SHOP:
        case MapZone::CLINT_SHOP:
        case MapZone::MARNIE_SHOP:
        case MapZone::ROBIN_SHOP:
            return true;
        case MapZone::FARM:
        case MapZone::DUNGEON:
        case MapZone::CABIN:
            return false;
    }
    return false;
}
}  // namespace

MainWindow::MainWindow(AudioManager& audioManager, QWidget* parent):
        QMainWindow(parent), audioManager(audioManager), stackedWidget(new QStackedWidget(this)) {
    setWindowTitle("Stardew Valley - Lobby");

    stackedWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setCentralWidget(stackedWidget);
    stackedWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    // Sin frameless: showFullScreen() ya quita las decoraciones
    setWindowFlags(Qt::Window);

    connectScreen = new ConnectScreen(this);
    lobbyScreen = new LobbyScreen(audioManager, this);
    resumeScreen = new ResumeGameScreen(this);
    inGameScreen = new InGameScreen(this);
    characterScreen = new CharacterCreationScreen(audioManager, this);
    settingsScreen = new SettingsScreen(audioManager, this);
    victoryScreen = new VictoryScreen(audioManager, this);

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
        connect(inGameScreen, &InGameScreen::moveRequested, connection.get(),
                &ServerConnection::move);
        connect(inGameScreen, &InGameScreen::selectSlotRequested, this, [this](uint8_t slot) {
            this->audioManager.playSound(SoundEffect::SELECT_SLOT);
            this->connection->selectSlot(slot);
        });
        connect(inGameScreen, &InGameScreen::toolRequested, this,
                [this](uint8_t tool, uint8_t direction) {
                    if (tool == static_cast<uint8_t>(Tools::WATERING_CAN)) {
                        this->audioManager.playSound(SoundEffect::WATERING_CAN);
                    } else {
                        this->audioManager.playSound(SoundEffect::TOOL_USE);
                    }
                    this->connection->face(direction);
                    this->connection->useTool(tool);
                });
        connect(inGameScreen, &InGameScreen::attackRequested, this, [this](uint8_t direction) {
            this->audioManager.playSound(SoundEffect::ATTACK);
            this->connection->attack(direction);
        });
        connect(inGameScreen, &InGameScreen::harvestRequested, this, [this](uint8_t direction) {
            this->audioManager.playSound(SoundEffect::HARVEST_CROP);
            this->connection->face(direction);
            this->connection->harvestCrop();
        });
        connect(inGameScreen, &InGameScreen::collectRequested, this, [this](uint8_t direction) {
            this->audioManager.playSound(SoundEffect::COLLECT_ANIMAL_PRODUCT);
            this->connection->face(direction);
            this->connection->collectAnimalProduct();
        });
        connect(inGameScreen, &InGameScreen::plantRequested, this,
                [this](uint8_t crop, uint8_t direction) {
                    this->audioManager.playSound(SoundEffect::PLANT_CROP);
                    this->connection->face(direction);
                    this->connection->plantCrop(crop);
                });
        connect(inGameScreen, &InGameScreen::decorationRequested, this,
                [this](uint8_t slot, uint16_t x, uint16_t y) {
                    this->audioManager.playSound(SoundEffect::PLACE_DECORATION);
                    this->connection->placeDecoration(slot, x, y);
                });
        connect(inGameScreen, &InGameScreen::npcRequested, this, [this](uint8_t poi) {
            this->audioManager.playSound(SoundEffect::NPC_INTERACT);
            this->connection->interactNpc(poi);
        });
        connect(inGameScreen, &InGameScreen::treasureRequested, this, [this](uint16_t chestId) {
            this->connection->interactChest(chestId, 0, 0, 1, 1);
            this->audioManager.playSound(SoundEffect::CHEST_OPEN);
        });
        connect(inGameScreen, &InGameScreen::chestRequested, this,
                [this](uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot, uint8_t quantity,
                       uint8_t action) {
                    this->audioManager.playSound(SoundEffect::CHEST_OPEN);
                    this->connection->interactChest(chestId, playerSlot, chestSlot, quantity,
                                                    action);
                });
        connect(inGameScreen, &InGameScreen::cheatRequested, connection.get(),
                &ServerConnection::cheat);
        connect(characterScreen, &CharacterCreationScreen::characterCreated, this,
                &MainWindow::onCharacterCreated);
        connect(lobbyScreen, &LobbyScreen::refreshRequested, connection.get(),
                &ServerConnection::listGames);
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
        connect(connection.get(), &ServerConnection::endDayOkReceived, this,
                [this]() { this->audioManager.playSound(SoundEffect::END_DAY); });
        connect(connection.get(), &ServerConnection::connectionLost, this,
                &MainWindow::onConnectionLost);
        connect(connection.get(), &ServerConnection::notificationsReceived, inGameScreen,
                &InGameScreen::showNotifications);
        connect(connection.get(), &ServerConnection::chatReceived, inGameScreen,
                &InGameScreen::showChat);
        connect(connection.get(), &ServerConnection::giftOfferReceived, inGameScreen,
                &InGameScreen::showGiftOffer);
        connect(connection.get(), &ServerConnection::giftResultReceived, inGameScreen,
                &InGameScreen::showGiftResult);
        connect(connection.get(), &ServerConnection::endDayOkReceived, inGameScreen,
                &InGameScreen::showEndDayOk);
        connect(connection.get(), &ServerConnection::dayEndedReceived, inGameScreen,
                &InGameScreen::showDayEnded);
        connect(inGameScreen, &InGameScreen::chatSubmitted, this, [this](const QString& text) {
            const std::string message = text.toStdString();
            if (message.rfind("/", 0) == 0) {
                this->connection->chatCommand(message);
            } else if (message.rfind("@", 0) == 0) {
                const auto space = message.find(' ');
                if (space != std::string::npos) {
                    this->connection->chatPrivate(message.substr(1, space - 1),
                                                  message.substr(space + 1));
                }
            } else {
                this->connection->chatBroadcast(message);
            }
        });
        connect(inGameScreen, &InGameScreen::dropRequested, this,
                [this](uint8_t slot, uint8_t quantity) {
                    this->connection->dropItem(slot, quantity);
                });
        connect(characterScreen, &CharacterCreationScreen::tributeMusicChanged, this,
                [this](bool indio) {
                    if (!inGame) {
                        this->audioManager.playMusic(indio ? MusicTrack::STARTUP_INDIO :
                                                             MusicTrack::STARTUP);
                    }
                });
        connect(inGameScreen, &InGameScreen::convertRequested, connection.get(),
                &ServerConnection::convertToMultiplayer);
        connect(inGameScreen, &InGameScreen::fullscreenToggled, this,
                &MainWindow::onFullscreenToggled);
        connect(inGameScreen, &InGameScreen::volumesChanged, this, [this](int sound, int music) {
            this->audioManager.setSoundVolume(static_cast<uint8_t>(sound));
            this->audioManager.setMusicVolume(static_cast<uint8_t>(music));
            QSettings settings("StardewValley", "TP");
            settings.setValue("sound_volume", sound);
            settings.setValue("music_volume", music);
        });
        connect(inGameScreen, &InGameScreen::exitRequested, this, &MainWindow::onExitToMenu);
        connect(inGameScreen, &InGameScreen::donateRequested, connection.get(),
                &ServerConnection::donateBundleItem);
        connect(inGameScreen, &InGameScreen::moneyRequested, connection.get(),
                &ServerConnection::donateMoney);
        connect(inGameScreen, &InGameScreen::giftRequested, connection.get(),
                &ServerConnection::giveGift);
        connect(inGameScreen, &InGameScreen::giftAnswered, connection.get(),
                &ServerConnection::respondGift);
        connect(inGameScreen, &InGameScreen::endDayAccepted, connection.get(),
                &ServerConnection::acceptEndDay);
        connect(inGameScreen, &InGameScreen::sleepRequested, connection.get(),
                &ServerConnection::sleep);
        connect(inGameScreen, &InGameScreen::leaveRequested, this, &MainWindow::onLeaveGame);
        connect(inGameScreen, &InGameScreen::gameWon, this, &MainWindow::onGameWon);
        connect(inGameScreen, &InGameScreen::respawnRequested, connection.get(),
                &ServerConnection::respawn);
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

    QSettings settings("StardewValley", "TP");
    settings.setValue("server_host", host);
    settings.setValue("server_port", port);
    audioManager.playUiClick();
    emit connectionReady();
    onChangeScreenRequested(ScreenType::MainMenu);
}

void MainWindow::centerOnScreen() {
    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen == nullptr) {
        return;
    }

    const QRect available = screen->availableGeometry();
    const QSize target = size().boundedTo(available.size());
    resize(target);
    move(available.x() + (available.width() - target.width()) / 2,
         available.y() + (available.height() - target.height()) / 2);
}

void MainWindow::registerScreen(ScreenType type, BaseScreen* screen) {
    screens[type] = screen;
    stackedWidget->addWidget(screen);

    // Conectar las señales de BaseScreen con los slots del gestor
    connect(screen, &BaseScreen::requestScreenChange, this, &MainWindow::onChangeScreenRequested);
    connect(screen, &BaseScreen::requestExitApp, this, &MainWindow::onExitAppRequested);
}

void MainWindow::onChangeScreenRequested(ScreenType nextScreen) {
    if (!screens.contains(nextScreen)) {
        return;
    }

    // Si salimos de la pantalla de customización sin confirmar, resetear el modo join
    BaseScreen* current = qobject_cast<BaseScreen*>(stackedWidget->currentWidget());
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
    stackedWidget->setCurrentWidget(target);

    // Hook al entrar a la nueva pantalla (p. ej. recargar datos de la sala)
    target->onEnter();
}

void MainWindow::onExitAppRequested() { close(); }

void MainWindow::onCharacterCreated(const CharacterConfig& config, int maxPlayers, bool multiplayer,
                                    const QString& mapId) {
    if (inGame)
        return;
    pendingPlayerName = config.name;
    const CharacterAppearance appearance = MainWindowConstants::toAppearance(config);
    pendingAppearance_ = appearance;

    if (joiningGame) {
        this->connection->joinGame(pendingInviteCode.toStdString(), config.name.toStdString(),
                                   sessionToken.toStdString(), appearance);
    } else {
        this->connection->createGame(QString("Partida de %1").arg(config.name).toStdString(),
                                     config.name.toStdString(),
                                     static_cast<uint8_t>(multiplayer ? maxPlayers : 1), appearance,
                                     mapId.toStdString());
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
    QSettings settings("StardewValley", "TP");
    gameIsOwner = settings.value("owner/" + inviteCode, false).toBool();
    joiningGame = false;
    const QString token = settings.value("session/" + inviteCode, QString()).toString();
    this->connection->joinGame(inviteCode.toStdString(), playerName.toStdString(),
                               token.toStdString());
}

void MainWindow::onLobbyResponse(const LobbyResponseMsg& response) {
    switch (response.operation) {
        case LobbyOperation::LIST_GAMES:
            if (response.ok()) {
                lobbyScreen->setGames(response.games);
            }
            return;
        case LobbyOperation::LIST_SAVED_GAMES:
            if (response.ok()) {
                const QStringList known = MainWindowConstants::knownGameCodes();
                QSettings settings("StardewValley", "TP");
                std::vector<SavedGameInfo> visible;
                for (SavedGameInfo game: response.savedGames) {
                    const QString code = QString::fromStdString(game.inviteCode);
                    if (!known.contains(code)) {
                        continue;
                    }
                    const QString savedName =
                            settings.value("playerName/" + code, QString()).toString();
                    if (!savedName.isEmpty()) {
                        game.playerName = savedName.toStdString();
                    }
                    const QStringList savedAppearance =
                            settings.value("appearance/" + code).toStringList();
                    if (savedAppearance.size() >= 7) {
                        game.appearance.skinIndex =
                                static_cast<uint8_t>(savedAppearance[0].toInt());
                        game.appearance.hairIndex =
                                static_cast<uint8_t>(savedAppearance[1].toInt());
                        game.appearance.hairColorIndex =
                                static_cast<uint8_t>(savedAppearance[2].toInt());
                        game.appearance.shirtIndex =
                                static_cast<uint8_t>(savedAppearance[3].toInt());
                        game.appearance.pantsIndex =
                                static_cast<uint8_t>(savedAppearance[4].toInt());
                        game.appearance.hatIndex = static_cast<uint8_t>(savedAppearance[5].toInt());
                        game.appearance.accessoryIndex =
                                static_cast<uint8_t>(savedAppearance[6].toInt());
                    }
                    visible.push_back(std::move(game));
                }
                resumeScreen->setGames(visible);
            }
            return;
        case LobbyOperation::CREATE_GAME:
            if (response.ok() && response.gameId.has_value() && response.playerId.has_value()) {
                const QString description =
                        QString("Partida %1 (código: %2, hasta %3 jugadores)")
                                .arg(*response.gameId)
                                .arg(QString::fromStdString(response.inviteCode.value_or("")))
                                .arg(response.maxPlayers.value_or(0));

                if (response.maxPlayers.value_or(0) > 1) {
                    QMessageBox::information(
                            this, "Partida creada",
                            QString("Código de invitación: %1\nCompartilo con tus amigos para que "
                                    "se unan.")
                                    .arg(QString::fromStdString(response.inviteCode.value_or(""))));
                }

                pendingInviteCode = QString::fromStdString(response.inviteCode.value_or(""));
                QSettings settings("StardewValley", "TP");
                settings.setValue("appearance/" + pendingInviteCode,
                                  QStringList{QString::number(pendingAppearance_.skinIndex),
                                              QString::number(pendingAppearance_.hairIndex),
                                              QString::number(pendingAppearance_.hairColorIndex),
                                              QString::number(pendingAppearance_.shirtIndex),
                                              QString::number(pendingAppearance_.pantsIndex),
                                              QString::number(pendingAppearance_.hatIndex),
                                              QString::number(pendingAppearance_.accessoryIndex)});
                gameIsMultiplayer = response.maxPlayers.value_or(0) > 1;
                gameIsOwner = true;
                enterGame(pendingPlayerName, description,
                          QString::fromStdString(response.sessionToken.value_or("")),
                          response.playerId);
                return;
            }
            break;
        case LobbyOperation::JOIN_GAME:
            if (response.ok() && response.gameId.has_value() && response.playerId.has_value()) {
                QSettings settings("StardewValley", "TP");
                settings.setValue("appearance/" + pendingInviteCode,
                                  QStringList{QString::number(pendingAppearance_.skinIndex),
                                              QString::number(pendingAppearance_.hairIndex),
                                              QString::number(pendingAppearance_.hairColorIndex),
                                              QString::number(pendingAppearance_.shirtIndex),
                                              QString::number(pendingAppearance_.pantsIndex),
                                              QString::number(pendingAppearance_.hatIndex),
                                              QString::number(pendingAppearance_.accessoryIndex)});
                enterGame(pendingPlayerName, QString("Partida %1").arg(response.gameId.value_or(0)),
                          QString::fromStdString(response.sessionToken.value_or("")),
                          response.playerId);
                return;
            }
            break;
        case LobbyOperation::CONVERT_TO_MULTIPLAYER:
            if (response.ok()) {
                gameIsMultiplayer = true;
                inGameScreen->setGameInfo(pendingInviteCode, true, gameIsOwner);
            }
            return;
        default:
            return;
    }
    audioManager.playUiClick();
    QMessageBox::warning(this, "Stardew Valley",
                         QString("%1 (código de error: %2)")
                                 .arg(MainWindowConstants::describeError(response.code))
                                 .arg(static_cast<int>(response.code)));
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
        QSettings settings("StardewValley", "TP");
        settings.setValue("session/" + pendingInviteCode, token);
        settings.setValue("owner/" + pendingInviteCode, gameIsOwner);
        settings.setValue("playerName/" + pendingInviteCode, playerName);
        MainWindowConstants::rememberGameCode(pendingInviteCode);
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
            const bool indio = CharacterPresets::isIndioSolari(playerIt->appearance);
            MusicTrack nextTrack = indio ? MusicTrack::GENERAL_INDIO : MusicTrack::GENERAL;
            if (zone == MapZone::DUNGEON) {
                nextTrack = MusicTrack::DUNGEON;
            } else if (isTownZone(zone)) {
                nextTrack = indio ? MusicTrack::TOWN_INDIO : MusicTrack::TOWN;
            }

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
    QMessageBox::critical(this, "Stardew Valley",
                          QString("Se perdió la conexión con el servidor: %1").arg(reason));
    close();
}
void MainWindow::onLeaveGame() {
    this->connection->quitGame();
    inGame = false;
    ownPlayerId.reset();
    ambientMusicTrack.reset();
    audioManager.playMusic(MusicTrack::STARTUP);
    sessionToken.clear();
    gameIsMultiplayer = false;
    gameIsOwner = false;
    inGameScreen->reset();
    setWindowTitle("Stardew Valley - Lobby");
    onChangeScreenRequested(ScreenType::Lobby);
}

void MainWindow::onExitToMenu() {
    this->connection->quitGame();
    inGame = false;
    ownPlayerId.reset();
    ambientMusicTrack.reset();
    sessionToken.clear();
    gameIsMultiplayer = false;
    gameIsOwner = false;
    inGameScreen->reset();
    setWindowTitle("Stardew Valley");
    onChangeScreenRequested(ScreenType::MainMenu);
}

void MainWindow::onGameWon() {
    if (!inGame) {
        return;
    }
    // La partida terminó: el servidor ya detuvo el game loop. Hay que salir de la partida en el
    // lobby para poder crear otra sin reiniciar el servidor.
    this->connection->quitGame();
    inGame = false;
    ownPlayerId.reset();
    ambientMusicTrack.reset();
    sessionToken.clear();
    pendingInviteCode.clear();
    gameIsMultiplayer = false;
    gameIsOwner = false;
    inGameScreen->reset();
    audioManager.stopMusic();
    audioManager.playMusic(MusicTrack::STARTUP);
    victoryScreen->setStats(victoryDay_, gameElapsed_.elapsed());
    setWindowTitle("Stardew Valley - ¡Victoria!");
    onChangeScreenRequested(ScreenType::Victory);
}

void MainWindow::onFullscreenToggled(bool fullscreen) {
    if (fullscreen) {
        setWindowState(Qt::WindowFullScreen);
    } else {
        setWindowState(Qt::WindowMaximized);
    }
}
