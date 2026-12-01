#ifndef WOOD_PANEL_H
#define WOOD_PANEL_H
#pragma once

#include <QFrame>


class WoodPanel: public QFrame {
public:
    explicit WoodPanel(QWidget* parent = nullptr);
    void setInnerOnly(bool innerOnly) { innerOnly_ = innerOnly; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    bool innerOnly_ = false;
};

#endif  // WOOD_PANEL_H
