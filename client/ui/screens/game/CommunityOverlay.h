#ifndef COMMUNITY_OVERLAY_H
#define COMMUNITY_OVERLAY_H

#include <vector>

#include "GamePopup.h"
#include "common/snapshots/CommunityCenterDTO.h"
#include "common/snapshots/Snapshot.h"

class QComboBox;
class QLabel;
class QSpinBox;
class QVBoxLayout;

// Progreso del centro comunitario y donaciones con elección de set, slot y cantidad.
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

#endif  // COMMUNITY_OVERLAY_H
