#include "GamePopup.h"

#include <QLabel>
#include <QPainter>

#include "character/CharacterRenderer.h"
#include "common/constants/ui/UIConstants.h"

GamePopup::GamePopup(QWidget* parent): QWidget(parent) {
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_StyledBackground, true);
    background = parchmentPixmap();

    content = new QVBoxLayout(this);
    content->setContentsMargins(30, 24, 30, 24);
    content->setSpacing(10);

    titleLabel = new QLabel(this);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("color: #6b2f10; font: bold 22px 'Sans';");

    messageLabel = new QLabel(this);
    messageLabel->setWordWrap(true);
    messageLabel->setAlignment(Qt::AlignCenter);
    messageLabel->setStyleSheet("color: #4a1c03; font: 14px 'Sans';");

    content->addWidget(titleLabel);
    content->addWidget(messageLabel);
}

void GamePopup::setPopupTitle(const QString& title) { titleLabel->setText(title); }

void GamePopup::setPopupMessage(const QString& message) { messageLabel->setText(message); }

void GamePopup::setBackgroundPixmap(const QPixmap& pixmap) { background = pixmap; }

QPixmap GamePopup::parchmentPixmap() { return QPixmap("assets/Menu/MailPanel.png"); }

QPixmap GamePopup::characterPixmap(const CharacterAppearance& appearance, int side) {
    CharacterConfig config;
    config.skinIndex = appearance.skinIndex;
    config.hairIndex = appearance.hairIndex;
    config.hairColorIndex = appearance.hairColorIndex;
    config.shirtIndex = appearance.shirtIndex;
    config.pantsIndex = appearance.pantsIndex;
    config.hatIndex = appearance.hatIndex;
    config.accessoryIndex = appearance.accessoryIndex;
    const CharacterRenderer renderer;
    return renderer.compose(config).scaled(side, side, Qt::KeepAspectRatio, Qt::FastTransformation);
}

QWidget* GamePopup::createCharacterBox(const CharacterAppearance& appearance, int side) {
    auto* box = new QLabel(this);
    box->setAlignment(Qt::AlignCenter);
    box->setPixmap(characterPixmap(appearance, side));
    box->setFixedSize(side + 16, side + 16);
    box->setStyleSheet("background: rgba(255, 238, 200, 190); "
                       "border: 2px solid #8b5a2b; border-radius: 8px;");
    return box;
}

void GamePopup::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    if (background.isNull()) {
        painter.fillRect(rect(), QColor("#202028"));
        return;
    }
    painter.drawPixmap(rect(),
                       background.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
}
