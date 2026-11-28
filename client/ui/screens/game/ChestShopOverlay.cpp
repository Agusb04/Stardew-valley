#include "ChestShopOverlay.h"

#include <QFormLayout>

#include "common/constants/ui/UIConstants.h"
#include "ui/utils/UiTheme.h"

ChestShopOverlay::ChestShopOverlay(QWidget* parent): GamePopup(parent) {
    titleLabel->setVisible(false);
    setWindowTitle("Carpintería de Robin");
    auto* layout = content;
    auto* title = new QLabel("Carpintería de Robin — Cofres", this);
    UiTheme::applyTitle(title, 18);
    layout->addWidget(title, 0, Qt::AlignCenter);
    auto* icon = new QLabel(this);
    icon->setPixmap(QPixmap(UIPaths::Caverns::CHEST)
                            .scaled(80, 80, Qt::KeepAspectRatio, Qt::FastTransformation));
    layout->addWidget(icon, 0, Qt::AlignCenter);
    balance = new QLabel(this);
    price = new QLabel(this);
    total = new QLabel(this);
    quantity = new QSpinBox(this);
    quantity->setRange(1, 99);
    UiTheme::applyField(quantity);
    auto* form = new QFormLayout();
    form->addRow("Oro disponible:", balance);
    form->addRow("Precio unitario:", price);
    form->addRow("Cantidad:", quantity);
    form->addRow("Total:", total);
    layout->addLayout(form);
    status = new QLabel(this);
    status->setWordWrap(true);
    status->setMinimumHeight(48);
    status->setTextFormat(Qt::PlainText);
    layout->addWidget(status);
    buy = new QPushButton("Comprar cofre(s)", this);
    UiTheme::applyButton(buy);
    refresh = new QPushButton("Actualizar", this);
    UiTheme::applyButton(refresh);
    auto* close = new QPushButton("Cerrar", this);
    UiTheme::applyButton(close);
    auto* buttons = new QHBoxLayout();
    buttons->addWidget(buy);
    buttons->addWidget(refresh);
    buttons->addWidget(close);
    layout->addLayout(buttons);
    resize(520, 420);

    connect(quantity, QOverload<int>::of(&QSpinBox::valueChanged), this,
            [this](int) { updateControls(); });
    connect(buy, &QPushButton::clicked, this, &ChestShopOverlay::purchase);
    connect(refresh, &QPushButton::clicked, this, &ChestShopOverlay::refreshRequested);
    connect(close, &QPushButton::clicked, this, &ChestShopOverlay::closeRequested);
    updateControls();
}

void ChestShopOverlay::begin(uint32_t gold) {
    phase = Phase::GREETING;
    gold_ = gold;
    unitPrice.reset();
    quantity->setValue(1);
    status->setText("Consultando a Robin...");
    updateControls();
}

void ChestShopOverlay::setGold(uint32_t gold) {
    if (gold_ != gold) {
        gold_ = gold;
        updateControls();
    }
}

void ChestShopOverlay::requestCatalog() {
    phase = Phase::CATALOG;
    unitPrice.reset();
    updateControls();
    emit commandRequested("/consultar_cofre");
}

void ChestShopOverlay::handleChat(const ChatDTO& chat) {
    if (!isVisible() || !chat.isPrivate || chat.senderId != 0 ||
        (chat.senderName != "Robin" && chat.senderName != "Sistema")) {
        return;
    }
    const QString text = QString::fromStdString(chat.text);
    if (phase == Phase::GREETING) {
        if (chat.senderName == "Robin" && text.startsWith("Hola, soy Robin.")) {
            requestCatalog();
            return;
        }
    } else if (phase == Phase::CATALOG && chat.senderName == "Robin" &&
               text.startsWith("Catálogo de Robin:")) {
        // The targeted catalog is short enough to fit the existing chat message limit.
        static const QRegularExpression quote(
                QStringLiteral(R"((?:^|\n)- cofre \([^\n]*\): comprás a ([0-9]+) monedas?\.)"));
        const auto match = quote.match(text);
        bool ok = false;
        const uint32_t value = match.captured(1).toUInt(&ok);
        if (match.hasMatch() && ok) {
            unitPrice = value;
            phase = Phase::READY;
            if (status->text() == "Consultando a Robin...") {
                status->setText("Elegí la cantidad y confirmá la compra.");
            }
        } else {
            phase = Phase::UNAVAILABLE;
            status->setText("Robin no tiene cofres disponibles hoy.");
        }
        updateControls();
        return;
    } else if (phase == Phase::PURCHASE &&
               (text.startsWith("Compraste ") || text.startsWith("No se pudo "))) {
        // Do not assume success from clicking the button: show the server response.
        status->setText(text);
        requestCatalog();
        return;
    } else if (phase == Phase::READY || phase == Phase::UNAVAILABLE) {
        return;
    }
    phase = Phase::UNAVAILABLE;
    unitPrice.reset();
    status->setText(text);
    updateControls();
}

void ChestShopOverlay::updateControls() {
    balance->setText(QString::number(gold_));
    const uint64_t cost = static_cast<uint64_t>(unitPrice.value_or(0)) * quantity->value();
    price->setText(unitPrice.has_value() ? QString::number(*unitPrice) : QString("—"));
    total->setText(unitPrice.has_value() ? QString::number(static_cast<qulonglong>(cost)) :
                                           QString("—"));
    const bool ready = phase == Phase::READY && unitPrice.has_value();
    quantity->setEnabled(ready);
    buy->setEnabled(ready && cost <= gold_);
    refresh->setEnabled(phase == Phase::READY || phase == Phase::UNAVAILABLE);
}

void ChestShopOverlay::purchase() {
    if (!buy->isEnabled()) {
        return;
    }
    phase = Phase::PURCHASE;
    status->setText("Esperando confirmación del servidor...");
    updateControls();
    emit commandRequested(QString("/comprar cofre %1").arg(quantity->value()));
}
