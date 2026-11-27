#include "ConnectScreen.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteLineEdit.h"
#include "ui/utils/SpriteUtils.h"
#include "ui/utils/WoodPanel.h"

ConnectScreen::ConnectScreen(QWidget* parent): BaseScreen(parent) {
    setBackgroundImage(UIPaths::SETTINGS_BG);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(60, 40, 60, 40);
    layout->setSpacing(16);
    layout->addStretch(1);

    auto* panel = new WoodPanel(this);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(110, 100, 110, 110);
    panelLayout->setSpacing(14);

    auto* title = new QLabel("Conectar al servidor", panel);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("color: #6b2f10; font: bold 26px 'Sans';");
    panelLayout->addWidget(title, 0, Qt::AlignCenter);

    auto* form = new QFormLayout();
    form->setSpacing(14);
    hostInput = new SpriteLineEdit(UIPaths::PLAIN_TEXT_INPUT, panel);
    portInput = new SpriteLineEdit(UIPaths::PLAIN_TEXT_INPUT, panel);
    hostInput->setAlignment(Qt::AlignCenter);
    portInput->setAlignment(Qt::AlignCenter);
    hostInput->setMaxLength(255);
    portInput->setMaxLength(5);
    hostInput->setPlaceholderText("IP del servidor");
    portInput->setPlaceholderText("Puerto");
    hostInput->setFixedSize(480, 100);
    portInput->setFixedSize(480, 100);
    form->addRow("IP del servidor", hostInput);
    form->addRow("Puerto", portInput);
    panelLayout->addLayout(form);

    errorLabel = new QLabel(panel);
    errorLabel->setAlignment(Qt::AlignCenter);
    errorLabel->setStyleSheet("color: #a11; font: bold 14px 'Sans';");
    errorLabel->setVisible(false);
    panelLayout->addWidget(errorLabel);

    layout->addWidget(panel, 0, Qt::AlignCenter);

    const QPixmap sheet = SpriteUtils::loadTransparentPixmap(UIPaths::LOBBY_BUTTONS);
    const SpriteUtils::ButtonStateRects connectRects = SpriteUtils::getLobbyButtonRects(1);
    const SpriteUtils::ButtonStateRects exitRects = SpriteUtils::getLobbyButtonRects(3);
    auto* connectButton =
            new SpriteButton(UIPaths::LOBBY_BUTTONS, connectRects.normal, connectRects.hover,
                             connectRects.pressed, connectRects.disabled, this);
    auto* exitButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, exitRects.normal, exitRects.hover,
                                        exitRects.pressed, exitRects.disabled, this);
    connectButton->setFixedSize(220, 152);
    exitButton->setFixedSize(220, 152);

    auto* buttons = new QHBoxLayout();
    buttons->addWidget(connectButton, 0, Qt::AlignCenter);
    buttons->addWidget(exitButton, 0, Qt::AlignCenter);
    layout->addLayout(buttons);
    layout->addStretch(2);

    connect(connectButton, &QPushButton::clicked, this, &ConnectScreen::tryConnect);
    connect(exitButton, &QPushButton::clicked, this, &BaseScreen::requestExitApp);
    connect(hostInput, &QLineEdit::returnPressed, this, &ConnectScreen::tryConnect);
    connect(portInput, &QLineEdit::returnPressed, this, &ConnectScreen::tryConnect);
}

void ConnectScreen::onEnter() {
    errorLabel->setVisible(false);
    hostInput->setErrorState(false);
    portInput->setErrorState(false);
    hostInput->clear();
    portInput->clear();
    hostInput->setFocus();
}

void ConnectScreen::showError(const QString& message) {
    errorLabel->setText(message);
    errorLabel->setVisible(true);
    hostInput->setErrorState(true);
    portInput->setErrorState(true);
}

void ConnectScreen::tryConnect() {
    const QString host = hostInput->text().trimmed();
    const QString port = portInput->text().trimmed();
    bool validPort = false;
    const int portNumber = port.toInt(&validPort);
    if (host.isEmpty() || !validPort || portNumber < 1 || portNumber > 65535) {
        showError("Ingresá una IP y un puerto válidos (entre 1 y 65535).");
        return;
    }

    hostInput->setErrorState(false);
    portInput->setErrorState(false);
    errorLabel->setVisible(false);
    playUiClick();
    emit connectRequested(host, port);
}
