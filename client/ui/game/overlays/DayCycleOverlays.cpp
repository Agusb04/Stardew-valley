#include "DayCycleOverlays.h"

#include "ui/widgets/UiTheme.h"

EndDayOverlay::EndDayOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Fin del día");
    setPopupTitle("Fin del día");
    accept = new QPushButton("OK", this);
    UiTheme::applyButton(accept);
    content->addWidget(accept);
    connect(accept, &QPushButton::clicked, this, &EndDayOverlay::accepted);
    resize(520, 240);
}

void EndDayOverlay::showDayEnd(uint16_t day) {
    messageLabel->setText(QString("El día terminó. ¿Continuar al Día %1?").arg(day));
    accept->setText("OK");
    show();
}

void EndDayOverlay::showVictory() {
    messageLabel->setText("¡Completaste el Centro Comunitario! ¡Ganaste!");
    accept->setText("Cerrar");
    show();
}

SleepOverlay::SleepOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Durmiendo");
    setPopupTitle("Durmiendo...");
    auto* wake = new QPushButton("Levantarme", this);
    UiTheme::applyButton(wake);
    content->addWidget(wake);
    connect(wake, &QPushButton::clicked, this, &SleepOverlay::wakeRequested);
    setCounts(1, 1);
    resize(480, 220);
}

void SleepOverlay::setCounts(int sleeping, int total) {
    messageLabel->setText(QString("Esperando a los demás jugadores...\nAcostados: %1/%2")
                                  .arg(sleeping)
                                  .arg(total));
}
