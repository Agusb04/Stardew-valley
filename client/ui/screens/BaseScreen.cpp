#include "BaseScreen.h"

#include <QImage>
#include <QPainter>

#include "ui/screens/buttons/SpriteButton.h"

BaseScreen::BaseScreen(QWidget* parent): QWidget(parent) {}

QPixmap BaseScreen::loadTransparentPixmap(const QString& path, QColor keyColor) {
    QImage image(path);
    image = image.convertToFormat(QImage::Format_ARGB32);
    QImage mask = image.createMaskFromColor(keyColor.rgb(), Qt::MaskOutColor);
    image.setAlphaChannel(mask);
    return QPixmap::fromImage(image);
}

SpriteButton* BaseScreen::createBackButton(ScreenType targetScreen) {
    const QString logicPath = "assets/Menu/SettingsLogicButtons.png";
    QPixmap sheet = loadTransparentPixmap(logicPath);

    int colW = sheet.width() / 6;
    int rowH = sheet.height() / 6;
    int y = 3 * rowH;
    int btnW = colW * 2;

    QRect normal(0, y, btnW, rowH);
    QRect hover(btnW, y, btnW, rowH);
    QRect pressed(btnW * 2, y, btnW, rowH);

    SpriteButton* backBtn = new SpriteButton(logicPath, normal, hover, pressed, normal, this);
    backBtn->setFixedSize(normal.width() * 0.35, normal.height() * 0.35);

    // Conexión automática para cambiar a la pantalla destino
    connect(backBtn, &QPushButton::clicked, this,
            [this, targetScreen]() { emit requestScreenChange(targetScreen); });

    return backBtn;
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
        painter.drawPixmap(rect(), backgroundPixmap);
    }
    QWidget::paintEvent(event);
}
