#include "ui/game/overlays/GamePopup.h"

#include <QLabel>
#include <QPainter>
#include <QPalette>

#include "common/constants/ui/UIConstants.h"
#include "render/character/CharacterRenderer.h"
#include "ui/widgets/UiTheme.h"

GamePopup::GamePopup(QWidget* parent): QWidget(parent) {
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_StyledBackground, true);
    background = parchmentPixmap();

    content = new QVBoxLayout(this);
    content->setContentsMargins(30, 24, 30, 24);
    content->setSpacing(10);

    QPalette ink = palette();
    ink.setColor(QPalette::WindowText, QColor(UiTheme::INK));
    setPalette(ink);

    titleLabel = new QLabel(this);
    titleLabel->setAlignment(Qt::AlignCenter);
    UiTheme::applyTitle(titleLabel, 18);

    messageLabel = new QLabel(this);
    messageLabel->setWordWrap(true);
    messageLabel->setAlignment(Qt::AlignCenter);
    UiTheme::applyLabel(messageLabel, 13);

    content->addWidget(titleLabel);
    content->addWidget(messageLabel);
}

void GamePopup::setPopupTitle(const QString& title) { titleLabel->setText(title); }

void GamePopup::setPopupMessage(const QString& message) { messageLabel->setText(message); }

void GamePopup::setBackgroundPixmap(const QPixmap& pixmap) { background = pixmap; }

QPixmap GamePopup::parchmentPixmap() { return QPixmap(UIPaths::Hud::MAIL_PANEL); }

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
    box->setStyleSheet(QString("background: rgba(255, 238, 200, 190); "
                               "border: 2px solid %1; border-radius: 8px;")
                               .arg(UiTheme::BORDER));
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
