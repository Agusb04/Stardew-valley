#include "LobbyPopup.h"

#include <QColor>
#include <QHBoxLayout>
#include <QLabel>
#include <QPalette>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/widgets/ParchmentPanel.h"
#include "ui/widgets/UiTheme.h"

namespace {

const char* toneColor(LobbyPopup::Tone tone) {
    switch (tone) {
        case LobbyPopup::Tone::Info:
            return UiTheme::TITLE;
        case LobbyPopup::Tone::Warning:
            return UiTheme::WARNING;
        case LobbyPopup::Tone::Error:
            return UiTheme::DANGER;
    }
    return UiTheme::TITLE;
}

}  // namespace

void LobbyPopup::information(QWidget* parent, const QString& title, const QString& message) {
    show(Tone::Info, parent, title, message);
}

void LobbyPopup::warning(QWidget* parent, const QString& title, const QString& message) {
    show(Tone::Warning, parent, title, message);
}

void LobbyPopup::critical(QWidget* parent, const QString& title, const QString& message) {
    show(Tone::Error, parent, title, message);
}

void LobbyPopup::show(Tone tone, QWidget* parent, const QString& title, const QString& message) {
    LobbyPopup popup(tone, parent);
    popup.setWindowTitle(title);
    popup.titleLabel->setText(title);
    popup.messageLabel->setText(message);
    popup.exec();
}

LobbyPopup::LobbyPopup(Tone tone, QWidget* parent): QDialog(parent) {
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setModal(true);

    QPalette ink = palette();
    ink.setColor(QPalette::WindowText, QColor(UiTheme::INK));
    setPalette(ink);

    auto* wrapper = new QVBoxLayout(this);
    wrapper->setContentsMargins(0, 0, 0, 0);

    auto* panel = new ParchmentPanel(this);
    wrapper->addWidget(panel);
    panel->content()->setContentsMargins(34, 26, 34, 26);
    panel->content()->setSpacing(14);

    titleLabel = new QLabel(panel);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet(UiTheme::labelStyle(20, true, toneColor(tone)));

    messageLabel = new QLabel(panel);
    messageLabel->setAlignment(Qt::AlignCenter);
    messageLabel->setWordWrap(true);
    UiTheme::applyLabel(messageLabel, 14);

    auto* acceptButton = new QPushButton("Aceptar", panel);
    UiTheme::applyButton(acceptButton, 14);
    acceptButton->setFixedWidth(140);
    connect(acceptButton, &QPushButton::clicked, this, &QDialog::accept);

    auto* buttonRow = new QHBoxLayout();
    buttonRow->addStretch();
    buttonRow->addWidget(acceptButton);
    buttonRow->addStretch();

    panel->content()->addWidget(titleLabel);
    panel->content()->addWidget(messageLabel, 1);
    panel->content()->addLayout(buttonRow);

    setMinimumSize(440, 230);
}
