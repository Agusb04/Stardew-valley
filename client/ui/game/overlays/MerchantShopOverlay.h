#ifndef MERCHANT_SHOP_OVERLAY_H
#define MERCHANT_SHOP_OVERLAY_H

#include <cstdint>
#include <optional>
#include <vector>

#include "common/messages/ChatDTO.h"
#include "ui/game/overlays/GamePopup.h"

class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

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
        uint16_t itemId = 0;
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

#endif  // MERCHANT_SHOP_OVERLAY_H
