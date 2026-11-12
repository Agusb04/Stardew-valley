#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include <cstdint>
#include <string>
#include <utility>

#include "ServerMessage.h"
#include "common/constants/model/CharacterAppearance.h"
#include "common/networking/socket.h"
#include "common/protocolo/protocol.h"

// Lado cliente del protocolo: contraparte de ServerProtocol y de LobbyCommandFactory.
class ClientProtocol: public Protocol {
private:
    LobbyResponseMsg receiveLobbyResponse();
    Snapshot receiveSnapshot();
    PlayerDTO receivePlayerDTO();
    EntityDTO receiveEntityDTO();
    ItemDTO receiveItemDTO();
    std::string receiveLengthPrefixedString();

public:
    explicit ClientProtocol(Socket&& skt): Protocol(std::move(skt)) {}

    // Pedidos de lobby
    void sendListGames();
    void sendCreateGame(const std::string& gameName, const std::string& playerName,
                        uint8_t maxPlayers, const CharacterAppearance& appearance = {},
                        const std::string& mapId = "default");
    // sessionToken vacío para un jugador nuevo; el token recibido antes para reconectarse.
    void sendConvertToMultiplayer();
    void sendQuitGame();
    void sendJoinGame(const std::string& inviteCode, const std::string& playerName,
                      const std::string& sessionToken = {},
                      const CharacterAppearance& appearance = {});

    // Bloquea hasta recibir un mensaje completo del servidor.
    // Lanza std::runtime_error si la conexión se cierra o la operación es desconocida.
    ServerMessage receiveMessage();
};

#endif  // CLIENT_PROTOCOL_H
