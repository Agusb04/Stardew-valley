#include "BaseScreen.h"

#include <QPainter>

#include "client/audio/AudioManager.h"
#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteUtils.h"

BaseScreen::BaseScreen(QWidget* parent, AudioManager* audioManager):
        QWidget(parent), audioManager(audioManager) {}

SpriteButton* BaseScreen::createBackButton(ScreenType targetScreen) {
    // Botón BACK común a todas las pantallas, del sprite de LobbyButtons.png.
    const SpriteUtils::ButtonStateRects rects = SpriteUtils::getLobbyButtonRects(5);
    SpriteButton* backBtn = new SpriteButton(UIPaths::LOBBY_BUTTONS, rects.normal, rects.hover,
                                             rects.pressed, rects.disabled, this);
    backBtn->setFixedSize(180, 140);

    connect(backBtn, &QPushButton::clicked, this, [this, targetScreen]() {
        playUiClick();
        emit requestScreenChange(targetScreen);
    });

    backButton = backBtn;
    return backBtn;
}

void BaseScreen::addBackButtonToLayout(QBoxLayout* parentLayout, ScreenType targetScreen) {
    Q_UNUSED(parentLayout);
    createBackButton(targetScreen);
    positionBackButton();
}

void BaseScreen::positionBackButton() {
    if (backButton == nullptr) {
        return;
    }
    backButton->setGeometry(width() - backButton->width() - 20,
                            height() - backButton->height() - 20, backButton->width(),
                            backButton->height());
    backButton->raise();
}

void BaseScreen::setBackgroundImage(const QString& imagePath) {
    backgroundPixmap = QPixmap(imagePath);
    update();
}

void BaseScreen::setBackgroundPixmap(const QPixmap& pixmap) {
    backgroundPixmap = pixmap;
    update();
}

void BaseScreen::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    if (!backgroundPixmap.isNull()) {
        // Escalar la imagen recortada para llenar la pantalla manteniendo nitidez
        QPixmap scaledBg =
                backgroundPixmap.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        painter.drawPixmap(rect(), scaledBg);
    }
    QWidget::paintEvent(event);
}

void BaseScreen::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    update();  // forzar repintado del fondo escalado
    positionBackButton();
}

void BaseScreen::playUiClick() {
    if (audioManager != nullptr) {
        audioManager->playUiClick();
    }
}
