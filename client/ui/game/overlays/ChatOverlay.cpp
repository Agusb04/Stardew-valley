#include "ChatOverlay.h"

#include <QToolButton>

#include "common/constants/ui/UIConstants.h"
#include "ui/game/overlays/OverlayUtils.h"
#include "ui/widgets/UiTheme.h"

ChatOverlay::ChatOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Chat");
    setPopupTitle("Chat");
    titleLabel->setVisible(false);
    messageLabel->setVisible(false);
    chatBackground = QPixmap(UIPaths::Hud::CHAT_BOX);

    auto* layout = content;
    layout->setContentsMargins(18, 22, 18, 66);
    layout->setSpacing(8);

    history = new QTextEdit(this);
    history->setStyleSheet(QString("background: rgba(0,0,0,0); color: #fff6dc; border: none; "
                                   "selection-background-color: #8b5a2b; %1")
                                   .arg(UiTheme::fontDeclaration(14)));
    history->setReadOnly(true);
    input = new QLineEdit(this);
    input->setFixedHeight(30);
    input->setStyleSheet(QString("background: rgba(0,0,0,0); color: #fff6dc; border: none; "
                                 "selection-background-color: #8b5a2b; %1")
                                 .arg(UiTheme::fontDeclaration(14)));
    input->setPlaceholderText("Escribí un mensaje o /comando ...");
    layout->addWidget(history);
    layout->addWidget(input);

    setFixedSize(520, 320);

    // Los cuatro botones usan los iconos reales dibujados en chat_box.png, escalados desde el
    // sprite original. No hay textos inventados: solo el recorte de cada icono.
    const auto makeButton = [this](int x, const QRect& crop, const QString& tooltip) {
        auto* button = new QToolButton(this);
        button->setIcon(OverlayUtils::chatButtonIcon(crop));
        button->setIconSize(QSize(36, 28));
        button->setFixedSize(48, 36);
        button->setGeometry(x, height() - 58, 48, 36);
        button->setCursor(Qt::PointingHandCursor);
        button->setToolTip(tooltip);
        button->setStyleSheet(
                QString("QToolButton { background: %1; border: 2px solid %2; border-radius: 6px; } "
                        "QToolButton:hover { background: %3; } "
                        "QToolButton:pressed { background: %2; }")
                        .arg(UiTheme::PARCHMENT, UiTheme::BORDER, UiTheme::LIGHT));
        return button;
    };
    quickButton = makeButton(12, QRect(28, 73, 10, 11), "Mensaje rápido: Hola");
    privateButton = makeButton(68, QRect(38, 74, 10, 7), "Mensaje privado (@nombre mensaje)");
    broadcastButton = makeButton(124, QRect(47, 74, 10, 7), "Mensaje para todos");
    helpButton = makeButton(180, QRect(57, 74, 8, 7), "Ver comandos disponibles");

    connect(quickButton, &QToolButton::clicked, this, [this]() {
        if (!input->text().startsWith('@') && !input->text().startsWith('/')) {
            input->setText("Hola!");
        }
        input->setFocus();
    });
    connect(privateButton, &QToolButton::clicked, this, [this]() {
        if (!input->text().startsWith('@')) {
            input->setText("@" + input->text());
        }
        input->setFocus();
        input->setCursorPosition(input->text().length());
    });
    connect(broadcastButton, &QToolButton::clicked, this, [this]() {
        QString text = input->text();
        if (text.startsWith('@') || text.startsWith('/')) {
            text.remove(0, 1);
        }
        input->setText(text);
        input->setFocus();
    });
    connect(helpButton, &QToolButton::clicked, this, [this]() {
        history->append("<span style='color:#ffd54f'><b>Comandos:</b> @nombre -mensaje- · "
                        "/consultar_catalogo · /comprar -producto- -cantidad- · "
                        "/vender -producto- -cantidad- </span>");
        input->setFocus();
    });

    connect(input, &QLineEdit::returnPressed, this, [this]() {
        const QString text = input->text().trimmed();
        if (!text.isEmpty()) {
            emit messageSubmitted(text);
            input->clear();
        }
    });
}

void ChatOverlay::append(const ChatDTO& chat) {
    history->append(QString("<span style='color:%1'><b>%2:</b> %3</span>")
                            .arg(OverlayUtils::chatColor(chat),
                                 QString::fromStdString(chat.senderName).toHtmlEscaped(),
                                 QString::fromStdString(chat.text).toHtmlEscaped()));
}

void ChatOverlay::focusInput() { input->setFocus(); }

void ChatOverlay::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    OverlayUtils::drawChatBackground(painter, chatBackground, rect());
}
