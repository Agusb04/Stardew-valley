#include "ConnectScreen.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteLineEdit.h"
#include "ui/utils/SpriteUtils.h"
#include "ui/utils/UiTheme.h"
#include "ui/utils/WoodPanel.h"

namespace {
QLabel* createCaption(const QString& text, QWidget* parent) {
    auto* label = new QLabel(text, parent);
    UiTheme::applyLabel(label, 12, true);
    return label;
}

QFrame* createSeparator(QWidget* parent) {
    auto* separator = new QFrame(parent);
    separator->setFrameShape(QFrame::HLine);
    separator->setStyleSheet("color: #C8922A;");
    return separator;
}
}  // namespace

ConnectScreen::ConnectScreen(QWidget* parent): BaseScreen(parent) {
    setBackgroundImage(UIPaths::SETTINGS_BG);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(40, 30, 40, 30);
    layout->addStretch(1);

    auto* group = new QVBoxLayout();
    group->setSpacing(24);
    group->setAlignment(Qt::AlignCenter);

    // Marco de madera real del juego.
    auto* panel = new WoodPanel(this);
    panel->setFixedSize(900, 560);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(110, 80, 110, 80);
    panelLayout->setSpacing(12);

    auto* title = new QLabel("Conectar al servidor", panel);
    title->setAlignment(Qt::AlignCenter);
    UiTheme::applyTitle(title, 26);
    panelLayout->addWidget(title, 0, Qt::AlignCenter);
    panelLayout->addWidget(createSeparator(panel));

    // Ambos campos usan el sprite PlainText real (normal / error / deshabilitado).
    panelLayout->addWidget(createCaption("IP DEL SERVIDOR", panel));
    hostInput = new SpriteLineEdit(UIPaths::PLAIN_TEXT_INPUT, panel);
    hostInput->setPlaceholderText("192.168.0.1");
    hostInput->setAlignment(Qt::AlignCenter);
    hostInput->setMaxLength(255);
    hostInput->setFixedSize(600, 124);
    panelLayout->addWidget(hostInput, 0, Qt::AlignCenter);

    panelLayout->addWidget(createCaption("PUERTO", panel));
    portInput = new SpriteLineEdit(UIPaths::PLAIN_TEXT_INPUT, panel);
    portInput->setPlaceholderText("24642");
    portInput->setAlignment(Qt::AlignCenter);
    portInput->setMaxLength(5);
    portInput->setFixedSize(600, 124);
    panelLayout->addWidget(portInput, 0, Qt::AlignCenter);

    errorLabel = new QLabel(panel);
    errorLabel->setAlignment(Qt::AlignCenter);
    UiTheme::applyError(errorLabel);
    errorLabel->setVisible(false);
    panelLayout->addWidget(errorLabel);
    panelLayout->addStretch();
    group->addWidget(panel, 0, Qt::AlignCenter);

    // Sprites reales LOAD y EXIT, sin reescalar.
    const SpriteUtils::ButtonStateRects loadRects = SpriteUtils::getLobbyButtonRects(1);
    const SpriteUtils::ButtonStateRects exitRects = SpriteUtils::getLobbyButtonRects(3);
    auto* connectButton =
            new SpriteButton(UIPaths::LOBBY_BUTTONS, loadRects.normal, loadRects.hover,
                             loadRects.pressed, loadRects.disabled, this);
    auto* exitButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, exitRects.normal, exitRects.hover,
                                        exitRects.pressed, exitRects.disabled, this);
    // Escala uniforme: cada botón conserva la proporción de su propio rect en el spritesheet.
    constexpr double BUTTON_SCALE = 0.55;
    connectButton->setFixedSize(static_cast<int>(loadRects.normal.width() * BUTTON_SCALE),
                                static_cast<int>(loadRects.normal.height() * BUTTON_SCALE));
    exitButton->setFixedSize(static_cast<int>(exitRects.normal.width() * BUTTON_SCALE),
                             static_cast<int>(exitRects.normal.height() * BUTTON_SCALE));

    auto* buttons = new QHBoxLayout();
    buttons->setSpacing(24);
    buttons->addWidget(connectButton, 0, Qt::AlignCenter);
    buttons->addWidget(exitButton, 0, Qt::AlignCenter);
    group->addLayout(buttons);

    layout->addLayout(group);
    layout->addStretch(1);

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
