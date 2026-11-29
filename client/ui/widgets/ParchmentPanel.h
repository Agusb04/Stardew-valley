#ifndef PARCHMENT_PANEL_H
#define PARCHMENT_PANEL_H
#pragma once

#include <QVBoxLayout>
#include <QWidget>

// Marco de pergamino compartido por los avisos del lobby y la tarjeta de la pantalla de victoria.
// Sólo dibuja el fondo y ofrece un layout para el contenido
class ParchmentPanel: public QWidget {
public:
    explicit ParchmentPanel(QWidget* parent = nullptr);

    QVBoxLayout* content() const { return content_; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QVBoxLayout* content_ = nullptr;
};

#endif  // PARCHMENT_PANEL_H
