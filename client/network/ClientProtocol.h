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
    void sendListSavedGames();
    void sendCreateGame(const std::string& gameName, const std::string& playerName,
                        uint8_t maxPlayers, const CharacterAppearance& appearance = {},
                        const std::string& mapId = "default", bool cheatsEnabled = true);
    // sessionToken vacío para un jugador nuevo; el token recibido antes para reconectarse.
    void sendConvertToMultiplayer(uint8_t maxPlayers);
    void sendQuitGame();
    void sendJoinGame(const std::string& inviteCode, const std::string& playerName,
                      const std::string& sessionToken = {},
                      const CharacterAppearance& appearance = {});

    // Pedidos de juego
    void sendMoveCommand(uint8_t direction, bool running = false);
    void sendFaceDirection(uint8_t direction);
    void sendRespawn();
    void sendDropItem(uint8_t slot, uint8_t quantity);
    void sendPlaceDecoration(uint8_t slot, uint32_t x, uint32_t y);
    void sendMoveDecoration(uint16_t objectId, uint8_t objectType, uint32_t x, uint32_t y);
    void sendRotateObject(uint16_t objectId);
    void sendPickupObject(uint16_t objectId, uint8_t objectType);
    void sendInteractChest(uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot,
                           uint8_t quantity, uint8_t action);
    void sendCheat(uint8_t code, uint8_t bundle, int32_t amount);
    void sendSelectSlot(uint8_t slot);
    void sendInteractNPC(uint8_t poi);
    void sendUseTool(uint8_t toolId);
    void sendPlantCrop(uint8_t cropId);
    void sendHarvestCrop();
    void sendAttack(uint8_t direction);
    void sendCollectAnimalProduct();
    void sendChatCommand(const std::string& command);
    void sendChatBroadcast(const std::string& message);
    void sendChatPrivate(const std::string& recipientName, const std::string& message);
    void sendGiveGift(uint16_t recipientId, uint8_t slot, uint8_t quantity);
    void sendRespondGift(uint32_t giftId, bool accept);
    void sendDonateBundleItem(uint8_t bundleId, uint8_t slot, uint8_t quantity);
    void sendDonateMoney(uint32_t amount);
    void sendAcceptEndDay();
    void sendSleep(bool sleeping);


    // Bloquea hasta recibir un mensaje completo del servidor.
    // Lanza std::runtime_error si la conexión se cierra o la operación es desconocida.
    ServerMessage receiveMessage();
};

#endif  // CLIENT_PROTOCOL_H
