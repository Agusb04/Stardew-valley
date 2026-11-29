#ifndef COMMUNITY_OVERLAY_H
#define COMMUNITY_OVERLAY_H

#include <cstdint>
#include <vector>

#include "common/snapshots/CommunityCenterDTO.h"
#include "common/snapshots/Snapshot.h"
#include "ui/game/overlays/GamePopup.h"

class QComboBox;
class QLabel;
class QSpinBox;
class QProgressBar;
class QPushButton;

// Progreso del centro comunitario y donaciones con elección de bundle e ítem válido.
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
    const BundleProgressDTO* selectedBundle() const;
    void refreshSelection();
    void refreshQuantity();

    QComboBox* bundle = nullptr;
    QComboBox* item = nullptr;
    QProgressBar* progress = nullptr;
    QLabel* requirements = nullptr;
    QWidget* itemPanel = nullptr;
    QWidget* moneyPanel = nullptr;
    QSpinBox* quantity = nullptr;
    QPushButton* donate = nullptr;
    QSpinBox* money = nullptr;
    QPushButton* donateMoney = nullptr;
    std::vector<BundleProgressDTO> bundles_;
    std::vector<ItemDTO> inventory_;
    uint32_t gold_{0};
};

#endif  // COMMUNITY_OVERLAY_H
