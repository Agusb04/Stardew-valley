#include "ConnectScreen.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteLineEdit.h"
#include "ui/utils/SpriteUtils.h"

ConnectScreen::ConnectScreen(QWidget* parent): BaseScreen(parent) {
    setBackgroundImage(UIPaths::SETTINGS_BG);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(60, 40, 60, 40);
    layout->setSpacing(16);
    layout->addStretch(1);

    auto* title = new QLabel("Conectar al servidor", this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("color: #7a1f00; font: bold 30px 'Sans';");
    layout->addWidget(title);

    auto* form = new QFormLayout();
    form->setSpacing(14);
    hostInput = new SpriteLineEdit(UIPaths::PLAIN_TEXT_INPUT, this);
    portInput = new SpriteLineEdit(UIPaths::PLAIN_TEXT_INPUT, this);
    hostInput->setAlignment(Qt::AlignCenter);
    portInput->setAlignment(Qt::AlignCenter);
    hostInput->setMaxLength(255);
    portInput->setMaxLength(5);
    QSettings settings("StardewValley", "TP");
    hostInput->setText(settings.value("server_host", "127.0.0.1").toString());
    portInput->setText(settings.value("server_port", "1234").toString());
    form->addRow("IP del servidor", hostInput);
    form->addRow("Puerto", portInput);
    layout->addLayout(form);

    errorLabel = new QLabel(this);
    errorLabel->setAlignment(Qt::AlignCenter);
    errorLabel->setStyleSheet("color: #a11; font: bold 14px 'Sans';");
    errorLabel->setVisible(false);
    layout->addWidget(errorLabel);

    const QPixmap sheet = SpriteUtils::loadTransparentPixmap(UIPaths::LOBBY_BUTTONS);
    const SpriteUtils::ButtonStateRects connectRects = SpriteUtils::getGrid3x5Rects(sheet, 1);
    const SpriteUtils::ButtonStateRects exitRects = SpriteUtils::getGrid3x5Rects(sheet, 2);
    auto* connectButton =
            new SpriteButton(UIPaths::LOBBY_BUTTONS, connectRects.normal, connectRects.hover,
                             connectRects.pressed, connectRects.disabled, this);
    auto* exitButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, exitRects.normal, exitRects.hover,
                                        exitRects.pressed, exitRects.disabled, this);
    connectButton->setFixedSize(240, 54);
    exitButton->setFixedSize(240, 54);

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
    hostInput->setFocus();
    hostInput->selectAll();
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
    QSettings settings("StardewValley", "TP");
    settings.setValue("server_host", host);
    settings.setValue("server_port", port);
    emit connectRequested(host, port);
}
