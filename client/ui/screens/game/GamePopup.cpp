#include "GamePopup.h"

#include <QFont>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QTextOption>

#include "character/CharacterRenderer.h"
#include "common/constants/ui/UIConstants.h"
#include "ui/utils/PixelText.h"

GamePopup::GamePopup(QWidget* parent): QWidget(parent) {
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_StyledBackground, true);
    background = parchmentPixmap();

    content = new QVBoxLayout(this);
    content->setContentsMargins(30, 24, 30, 24);
    content->setSpacing(10);

    QPalette ink = palette();
    ink.setColor(QPalette::WindowText, QColor("#4a1c03"));
    setPalette(ink);

    titleLabel = new PixelLabel(this);
    titleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont("DejaVu Sans Mono");
    titleFont.setPixelSize(18);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    titleLabel->setPixelScale(3);
    QPalette titleInk = titleLabel->palette();
    titleInk.setColor(QPalette::WindowText, QColor("#6b2f10"));
    titleLabel->setPalette(titleInk);

    messageLabel = new PixelLabel(this);
    messageLabel->setWordWrap(true);
    messageLabel->setAlignment(Qt::AlignCenter);
    QFont messageFont("DejaVu Sans Mono");
    messageFont.setPixelSize(13);
    messageLabel->setFont(messageFont);
    messageLabel->setPalette(ink);

    content->addWidget(titleLabel);
    content->addWidget(messageLabel);
}

void PixelLabel::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const QColor ink = palette().color(QPalette::WindowText);
    const int lineHeight = 8 * pixelScale_;
    const QStringList lines = text().split('\n');
    int y = rect().y() + (rect().height() - lines.size() * lineHeight) / 2;
    for (const QString& line: lines) {
        const QSize lineSize = PixelText::size(line, pixelScale_);
        int x = rect().x();
        if ((alignment() & Qt::AlignRight) != 0) {
            x += rect().width() - lineSize.width();
        } else if ((alignment() & Qt::AlignHCenter) != 0) {
            x += (rect().width() - lineSize.width()) / 2;
        }
        PixelText::draw(painter, line, QPoint(x, y), ink, pixelScale_);
        y += lineHeight;
    }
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
