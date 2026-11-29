#ifndef HOTBAR_WIDGET_H
#define HOTBAR_WIDGET_H
#pragma once

#include <QPoint>
#include <QVector>
#include <cstdint>
#include <optional>

#include "ui/widgets/WoodPanel.h"

class ClientState;
class QDragEnterEvent;
class QDropEvent;
class QEvent;
class QLabel;

// Barra de 9 ranuras sobre el panel de madera. Dueño de su selección, del drag&drop y de
// ubicarse en el borde inferior de la pantalla: la vista de juego solo le pasa el snapshot.
class HotbarWidget: public WoodPanel {
    Q_OBJECT

public:
    explicit HotbarWidget(ClientState& state, QWidget* parent = nullptr);

    void render(uint8_t selectedSlot);
    void reset();
    void reposition();

signals:
    void slotSelected(uint8_t slot);
    void chestDropRequested(uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot,
                            uint8_t quantity);
    void objectPickupRequested(uint16_t objectId, uint8_t objectType);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    ClientState& state_;
    QVector<QLabel*> slots_;
    std::optional<QPoint> dragOrigin_;
    QString lastKey_;
};

#endif  // HOTBAR_WIDGET_H
