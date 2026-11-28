#ifndef CHEST_SHOP_OVERLAY_H
#define CHEST_SHOP_OVERLAY_H

#include <cstdint>
#include <optional>

#include "GamePopup.h"
#include "common/messages/ChatDTO.h"

class QLabel;
class QPushButton;
class QSpinBox;

// Compra de cofres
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

#endif  // CHEST_SHOP_OVERLAY_H
