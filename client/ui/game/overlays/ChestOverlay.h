#ifndef CHEST_OVERLAY_H
#define CHEST_OVERLAY_H

#include <QPoint>
#include <cstdint>
#include <optional>
#include <vector>

#include "common/snapshots/Snapshot.h"
#include "ui/game/overlays/GamePopup.h"

class QDragEnterEvent;
class QDropEvent;
class QLabel;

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

#endif  // CHEST_OVERLAY_H
