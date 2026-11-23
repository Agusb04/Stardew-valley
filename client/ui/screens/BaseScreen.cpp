#include "BaseScreen.h"

#include <QPainter>

#include "client/audio/AudioManager.h"
#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteUtils.h"

BaseScreen::BaseScreen(QWidget* parent, AudioManager* audioManager):
        QWidget(parent), audioManager(audioManager) {}

SpriteButton* BaseScreen::createBackButton(ScreenType targetScreen) {
    const QString logicPath = UIPaths::SETTINGS_LOGIC_BUTTONS;
    QPixmap sheet = SpriteUtils::loadTransparentPixmap(logicPath);

    int colW = sheet.width() / 6;
    int rowH = sheet.height() / 6;
    int y = 3 * rowH;
    int btnW = colW * 2;

    QRect normal(0, y, btnW, rowH);
    QRect hover(btnW, y, btnW, rowH);
    QRect pressed(btnW * 2, y, btnW, rowH);

    SpriteButton* backBtn = new SpriteButton(logicPath, normal, hover, pressed, normal, this);

    // Sugerimos un tamaño mínimo/preferido
    backBtn->setMinimumSize(120, 40);

    connect(backBtn, &QPushButton::clicked, this, [this, targetScreen]() {
        playUiClick();
        emit requestScreenChange(targetScreen);
    });

    return backBtn;
}

void BaseScreen::addBackButtonToLayout(QBoxLayout* parentLayout, ScreenType targetScreen) {
    if (!parentLayout)
        return;

    QHBoxLayout* bottomLayout = new QHBoxLayout();
    bottomLayout->addStretch();
    bottomLayout->addWidget(createBackButton(targetScreen));
    parentLayout->addLayout(bottomLayout);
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
}

void BaseScreen::playUiClick() {
    if (audioManager != nullptr) {
        audioManager->playUiClick();
    }
}
