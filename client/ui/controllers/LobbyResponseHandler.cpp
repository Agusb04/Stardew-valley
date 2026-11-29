#include "ui/controllers/LobbyResponseHandler.h"

#include <QStringList>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "client/audio/AudioManager.h"
#include "client/game/SavedAppearance.h"
#include "client/ui/screens/game/InGameScreen.h"
#include "client/ui/screens/lobby/LobbyScreen.h"
#include "client/ui/screens/resume/ResumeGameScreen.h"
#include "client/ui/widgets/LobbyPopup.h"
#include "common/constants/lobby/GameResultCode.h"
#include "common/constants/lobby/LobbyTexts.h"
#include "settings/ClientSettings.h"

namespace {

const char* describeError(GameResultCode code) {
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

QStringList appearanceList(const CharacterAppearance& appearance) {
    return QStringList{
            QString::number(appearance.skinIndex),      QString::number(appearance.hairIndex),
            QString::number(appearance.hairColorIndex), QString::number(appearance.shirtIndex),
            QString::number(appearance.pantsIndex),     QString::number(appearance.hatIndex),
            QString::number(appearance.accessoryIndex)};
}

std::optional<CharacterAppearance> parseAppearance(const QStringList& values) {
    if (values.size() < 7) {
        return std::nullopt;
    }
    int parsed[7] = {};
    for (int i = 0; i < 7; ++i) {
        bool ok = false;
        parsed[i] = values[i].toInt(&ok);
        if (!ok || parsed[i] < 0 || parsed[i] > 255) {
            return std::nullopt;
        }
    }
    CharacterAppearance appearance;
    appearance.skinIndex = static_cast<uint8_t>(parsed[0]);
    appearance.hairIndex = static_cast<uint8_t>(parsed[1]);
    appearance.hairColorIndex = static_cast<uint8_t>(parsed[2]);
    appearance.shirtIndex = static_cast<uint8_t>(parsed[3]);
    appearance.pantsIndex = static_cast<uint8_t>(parsed[4]);
    appearance.hatIndex = static_cast<uint8_t>(parsed[5]);
    appearance.accessoryIndex = static_cast<uint8_t>(parsed[6]);
    return appearance;
}

// Sólo se listan las partidas recordadas, con el nombre y la apariencia guardados para ese
// código. El servidor no conoce esos datos del cliente.
std::vector<SavedGameInfo> visibleGames(const std::vector<SavedGameInfo>& savedGames) {
    const QStringList known = ClientSettings::knownGameCodes();
    std::vector<SavedGameInfo> visible;
    for (SavedGameInfo game: savedGames) {
        const QString code = QString::fromStdString(game.inviteCode);
        if (!known.contains(code)) {
            continue;
        }
        const QString savedName = ClientSettings::playerName(code);
        if (!savedName.isEmpty()) {
            game.playerName = savedName.toStdString();
        }
        const auto savedAppearance = parseAppearance(ClientSettings::appearance(code));
        if (SavedAppearance::shouldOverride(game.appearance, savedAppearance)) {
            game.appearance = *savedAppearance;
        }
        visible.push_back(std::move(game));
    }
    return visible;
}

}  // namespace

LobbyResponseHandler::LobbyResponseHandler(Context context, QObject* parent):
        QObject(parent), context_(std::move(context)) {}

void LobbyResponseHandler::handle(const LobbyResponseMsg& response) {
    switch (response.operation) {
        case LobbyOperation::LIST_GAMES:
            if (response.ok()) {
                context_.lobbyScreen->setGames(response.games);
            }
            return;
        case LobbyOperation::LIST_SAVED_GAMES:
            if (response.ok()) {
                context_.resumeScreen->setGames(visibleGames(response.savedGames));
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
                    LobbyPopup::information(
                            context_.dialogParent, "Partida creada",
                            QString("Código de invitación: %1\nCompartilo con tus amigos para que "
                                    "se unan.")
                                    .arg(QString::fromStdString(response.inviteCode.value_or(""))));
                }

                *context_.pendingInviteCode =
                        QString::fromStdString(response.inviteCode.value_or(""));
                ClientSettings::setAppearance(*context_.pendingInviteCode,
                                              appearanceList(*context_.pendingAppearance));
                *context_.gameIsMultiplayer = response.maxPlayers.value_or(0) > 1;
                *context_.gameIsOwner = true;
                context_.enterGame(*context_.pendingPlayerName, description,
                                   QString::fromStdString(response.sessionToken.value_or("")),
                                   response.playerId);
                return;
            }
            break;
        case LobbyOperation::JOIN_GAME:
            if (response.ok() && response.gameId.has_value() && response.playerId.has_value()) {
                ClientSettings::setAppearance(*context_.pendingInviteCode,
                                              appearanceList(*context_.pendingAppearance));
                context_.enterGame(*context_.pendingPlayerName,
                                   QString("Partida %1").arg(response.gameId.value_or(0)),
                                   QString::fromStdString(response.sessionToken.value_or("")),
                                   response.playerId);
                return;
            }
            break;
        case LobbyOperation::CONVERT_TO_MULTIPLAYER:
            if (response.ok()) {
                *context_.gameIsMultiplayer = true;
                context_.inGameScreen->setGameInfo(*context_.pendingInviteCode, true,
                                                   *context_.gameIsOwner);
            }
            return;
        default:
            return;
    }
    context_.audioManager->playUiClick();
    LobbyPopup::warning(context_.dialogParent, "Stardew Valley",
                        QString("%1 (código de error: %2)")
                                .arg(describeError(response.code))
                                .arg(static_cast<int>(response.code)));
}
