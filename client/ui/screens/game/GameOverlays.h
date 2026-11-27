#ifndef GAME_OVERLAYS_H
#define GAME_OVERLAYS_H

#include <QLineEdit>
#include <QPixmap>
#include <QPoint>
#include <QTextEdit>
#include <QWidget>
#include <memory>
#include <optional>
#include <vector>

#include "GamePopup.h"
#include "common/map/MapData.h"
#include "common/messages/ChatDTO.h"
#include "common/messages/GiftDTO.h"
#include "common/snapshots/CommunityCenterDTO.h"
#include "common/snapshots/Snapshot.h"

class QCheckBox;
class QComboBox;
class QDragEnterEvent;
class QDropEvent;
class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;
class QTableWidget;
class QToolButton;
class QVBoxLayout;
class SpriteButton;

// HUD superior dibujado sobre el sprite del reloj del juego.
class HudWidget: public QWidget {
    Q_OBJECT
public:
    explicit HudWidget(QWidget* parent = nullptr);
    void setTime(uint8_t hour, uint8_t minute);
    void setData(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold, uint16_t energy,
                 uint16_t maxEnergy, uint16_t hp, uint16_t maxHp, uint8_t selectedSlot);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    uint16_t day_{1};
    uint8_t hour_{6};
    uint8_t minute_{0};
    uint32_t gold_{0};
    uint16_t energy_{0};
    uint16_t maxEnergy_{1};
    uint16_t hp_{0};
    uint16_t maxHp_{1};
    uint8_t selectedSlot_{0};
};

// Chat flotante: muestra broadcast/privado y permite escribir comandos.
class ChatOverlay: public GamePopup {
    Q_OBJECT
public:
    explicit ChatOverlay(QWidget* parent = nullptr);
    void append(const ChatDTO& chat);
    void focusInput();

signals:
    void messageSubmitted(const QString& text);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QTextEdit* history = nullptr;
    QLineEdit* input = nullptr;
    QToolButton* quickButton = nullptr;
    QToolButton* privateButton = nullptr;
    QToolButton* broadcastButton = nullptr;
    QToolButton* helpButton = nullptr;
    QPixmap chatBackground;
};

// Compra de cofres: el precio y el resultado vienen de Robin por el chat del servidor.
class ChestShopOverlay: public GamePopup {
    Q_OBJECT

public:
    explicit ChestShopOverlay(QWidget* parent = nullptr);
    void begin(uint32_t gold);
    void setGold(uint32_t gold);
    void handleChat(const ChatDTO& chat);

signals:
    void commandRequested(const QString& command);
    void closeRequested();
    void refreshRequested();

private:
    enum class Phase { GREETING, CATALOG, READY, PURCHASE, UNAVAILABLE };
    void requestCatalog();
    void updateControls();
    void purchase();

    Phase phase = Phase::UNAVAILABLE;
    uint32_t gold_ = 0;
    std::optional<uint32_t> unitPrice;
    QLabel* balance = nullptr;
    QLabel* price = nullptr;
    QLabel* total = nullptr;
    QLabel* status = nullptr;
    QSpinBox* quantity = nullptr;
    QPushButton* buy = nullptr;
    QPushButton* refresh = nullptr;
};

// Cofre de la granja: grilla de 30 ranuras y selección de slot/cantidad para depositar o retirar.
class ChestOverlay: public GamePopup {
    Q_OBJECT

public:
    explicit ChestOverlay(QWidget* parent = nullptr);
    uint16_t chestId() const { return chestId_; }
    void begin(uint16_t chestId, const std::vector<ItemDTO>& chestItems,
               const std::vector<ItemDTO>& playerItems);
    void refresh(const std::vector<ItemDTO>& chestItems, const std::vector<ItemDTO>& playerItems);

signals:
    void transferRequested(uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot,
                           uint8_t quantity, uint8_t action);
    void closeRequested();

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    static int labelSlot(const std::vector<QLabel*>& labels, QLabel* label);
    void refreshGrid();
    void refreshPlayerGrid();
    void handleDrop(QDropEvent* event, QLabel* target);

    std::optional<QPoint> dragOrigin_;
    uint16_t chestId_ = 0;
    std::vector<ItemDTO> chestItems_;
    std::vector<ItemDTO> playerItems_;
    std::vector<QLabel*> slots_;
    std::vector<QLabel*> playerSlots_;
};

// Tienda genérica de un comerciante (Pierre, Clint, Marnie): lista el catálogo que devuelve el
// servidor por chat privado y manda /comprar y /vender. El servidor valida todo.
class MerchantShopOverlay: public GamePopup {
    Q_OBJECT

public:
    explicit MerchantShopOverlay(QWidget* parent = nullptr);
    void begin(const QString& merchantName, uint32_t gold);
    void setGold(uint32_t gold);
    void handleChat(const ChatDTO& chat);

signals:
    void commandRequested(const QString& command);
    void closeRequested();

private:
    struct Row {
        QString key;
        QString name;
        std::optional<uint32_t> buyPrice;
        std::optional<uint32_t> sellPrice;
    };
    void requestCatalog();
    void fillTable(const QString& catalogText);
    void updateControls();
    const Row* selectedRow() const;
    void trade(const QString& verb);

    QString merchant_;
    uint32_t gold_ = 0;
    bool waitingGreeting_ = false;
    std::vector<Row> rows_;
    QLabel* title = nullptr;
    QLabel* balance = nullptr;
    QLabel* status = nullptr;
    QTableWidget* table = nullptr;
    QSpinBox* quantity = nullptr;
    QPushButton* buy = nullptr;
    QPushButton* sell = nullptr;
};

// Menú in-game (E / Escape): volúmenes, código multiplayer y salir.
class MenuOverlay: public GamePopup {
    Q_OBJECT
public:
    explicit MenuOverlay(QWidget* parent = nullptr);
    void setGameInfo(const QString& inviteCode, bool multiplayer, bool owner);
    void setAudioVolumes(int soundVolume, int musicVolume);
    void setAppearance(const CharacterAppearance& appearance);

signals:
    void convertRequested(uint8_t maxPlayers);
    void exitRequested();
    void fullscreenToggled(bool enabled);
    void volumesChanged(int sound, int music);

private:
    QSlider* sound = nullptr;
    QSlider* music = nullptr;
    QCheckBox* fullscreen = nullptr;
    QPushButton* convert = nullptr;
    QSpinBox* maxPlayers = nullptr;
    QLabel* inviteLabel = nullptr;
    QWidget* characterBox = nullptr;
};

// Mapa general (M): zonas del WorldMap y posiciones en tiempo real.
class MapOverlay: public QWidget {
    Q_OBJECT
public:
    explicit MapOverlay(QWidget* parent = nullptr);
    void setData(std::shared_ptr<const WorldMap> world, const Snapshot& snapshot);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::shared_ptr<const WorldMap> world_;
    Snapshot snapshot_;
};

// Progreso del centro comunitario (F) y donaciones con elección de set, slot y cantidad.
// El servidor valida qué ítem/calidad acepta cada set; acá sólo se arma el pedido.
class CommunityOverlay: public GamePopup {
    Q_OBJECT
public:
    explicit CommunityOverlay(QWidget* parent = nullptr);
    void setBundles(const std::vector<BundleProgressDTO>& bundles);
    void setInventory(const std::vector<ItemDTO>& inventory, uint32_t gold);

signals:
    void donateRequested(uint8_t bundle, uint8_t slot, uint8_t quantity);
    void moneyRequested(uint32_t amount);

private:
    void refreshSlotInfo();

    QVBoxLayout* list = nullptr;
    QComboBox* bundle = nullptr;
    QSpinBox* slot = nullptr;
    QSpinBox* quantity = nullptr;
    QLabel* slotInfo = nullptr;
    QSpinBox* money = nullptr;
    std::vector<ItemDTO> inventory_;
};

// Quien regala elige la cantidad antes de enviar la propuesta.
class GiftComposeDialog: public GamePopup {
    Q_OBJECT
public:
    explicit GiftComposeDialog(QWidget* parent = nullptr);
    void begin(uint16_t recipientId, const QString& recipientName, uint8_t slot, uint16_t itemId,
               uint8_t maxQuantity);

signals:
    void confirmed(uint16_t recipientId, uint8_t slot, uint8_t quantity);
    void cancelled();

private:
    uint16_t recipientId_ = 0;
    uint8_t slot_ = 0;
    QLabel* icon_ = nullptr;
    QLabel* detail_ = nullptr;
    QSpinBox* quantity_ = nullptr;
};

// Propuesta de regalo con Aceptar / Rechazar.
class GiftDialog: public GamePopup {
    Q_OBJECT
public:
    explicit GiftDialog(QWidget* parent = nullptr);
    void setOffer(const GiftOfferDTO& offer);

signals:
    void answered(uint32_t giftId, bool accept);

private:
    uint32_t currentId = 0;
    QLabel* icon_ = nullptr;
};

// Confirmación de fin de día y pantalla de victoria.
class EndDayOverlay: public GamePopup {
    Q_OBJECT
public:
    explicit EndDayOverlay(QWidget* parent = nullptr);
    void showDayEnd(uint16_t day);
    void showVictory();

signals:
    void accepted();

private:
    QPushButton* accept = nullptr;
};

// Cartel de espera al dormir: cuántos jugadores ya están acostados. Levantarse cancela.
class SleepOverlay: public GamePopup {
    Q_OBJECT
public:
    explicit SleepOverlay(QWidget* parent = nullptr);
    void setCounts(int sleeping, int total);

signals:
    void wakeRequested();
};

// Pantalla de muerte. En singleplayer permite reaparecer; en multijugador espera al día siguiente.
class DeathOverlay: public GamePopup {
    Q_OBJECT
public:
    explicit DeathOverlay(QWidget* parent = nullptr);
    void setMultiplayer(bool multiplayer);

signals:
    void respawnRequested();

private:
    QPushButton* respawn = nullptr;
};

// Panel de cheats (F1).
class CheatPanel: public GamePopup {
    Q_OBJECT
public:
    explicit CheatPanel(QWidget* parent = nullptr);

signals:
    void cheatRequested(uint8_t code, uint8_t bundle, int32_t amount);
};

#endif  // GAME_OVERLAYS_H
