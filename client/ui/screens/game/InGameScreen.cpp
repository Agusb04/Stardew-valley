#include "InGameScreen.h"

#include <QVBoxLayout>

#include "common/constants/ui/UIConstants.h"

InGameScreen::InGameScreen(QWidget* parent): BaseScreen(parent), statusLabel(new QLabel(this)) {
    setBackgroundImage(UIPaths::SETTINGS_BG);

    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setWordWrap(true);
    statusLabel->setStyleSheet("font-size: 22px; color: #3b2a14;");
    statusLabel->setText("Conectado. La vista de juego todavía no está implementada.");

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);
    mainLayout->addStretch();
    mainLayout->addWidget(statusLabel);
    mainLayout->addStretch();
}

void InGameScreen::setStatus(const QString& text) { statusLabel->setText(text); }
