#include "GameOverlays.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QMimeData>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QRect>
#include <QRegularExpression>
#include <QSettings>
#include <QSignalBlocker>
#include <QSize>
#include <QSlider>
#include <QSpinBox>
#include <QTableWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "HotbarIcon.h"
#include "ItemIcon.h"
#include "common/constants/model/BundleId.h"
#include "common/constants/model/CheatCode.h"
#include "common/constants/model/MapZone.h"
#include "common/constants/ui/UIConstants.h"
#include "common/snapshots/PositionScale.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteUtils.h"
#include "ui/utils/UiTheme.h"

namespace {

// Ventana independiente: al cerrarse no deja píxeles dibujados en el padre.
void makePopup(QWidget* widget) {
    widget->setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    widget->setAttribute(Qt::WA_StyledBackground, true);
}

// chat_box.png es solo 75x84: estirarlo entero deformaba el marco y los iconos. Se dibuja como
// nine-slice (bordes a tamaño original, centro elástico) y la franja inferior con los botones
// queda anclada a la izquierda, sin estirar los dibujos.
void drawChatBackground(QPainter& painter, const QPixmap& pixmap, const QRect& rect) {
    if (pixmap.isNull()) {
        painter.fillRect(rect, QColor("#1e1414"));
        return;
    }
    constexpr int LEFT = 3;
    constexpr int RIGHT = 3;
    constexpr int TOP = 14;
    constexpr int BOTTOM = 13;
    const int srcW = pixmap.width();
    const int srcH = pixmap.height();
    const QRect dst(rect);

    painter.drawPixmap(QRect(dst.left(), dst.top(), LEFT, TOP), pixmap, QRect(0, 0, LEFT, TOP));
    painter.drawPixmap(QRect(dst.left() + LEFT, dst.top(), dst.width() - LEFT - RIGHT, TOP), pixmap,
                       QRect(LEFT, 0, srcW - LEFT - RIGHT, TOP));
    painter.drawPixmap(QRect(dst.right() - RIGHT, dst.top(), RIGHT, TOP), pixmap,
                       QRect(srcW - RIGHT, 0, RIGHT, TOP));

    painter.drawPixmap(QRect(dst.left(), dst.top() + TOP, LEFT, dst.height() - TOP - BOTTOM),
                       pixmap, QRect(0, TOP, LEFT, srcH - TOP - BOTTOM));
    painter.drawPixmap(QRect(dst.left() + LEFT, dst.top() + TOP, dst.width() - LEFT - RIGHT,
                             dst.height() - TOP - BOTTOM),
                       pixmap, QRect(LEFT, TOP, srcW - LEFT - RIGHT, srcH - TOP - BOTTOM));
    painter.drawPixmap(
            QRect(dst.right() - RIGHT, dst.top() + TOP, RIGHT, dst.height() - TOP - BOTTOM), pixmap,
            QRect(srcW - RIGHT, TOP, RIGHT, srcH - TOP - BOTTOM));

    // La franja inferior del sprite tiene los cuatro iconos en miniatura. No la dibujamos: esos
    // mismos iconos ya están arriba como botones grandes y funcionales, y repetirlos abajo
    // parecía un bug visual.
    const QRect bottom(dst.left(), dst.bottom() - BOTTOM + 1, dst.width(), BOTTOM);
    painter.fillRect(bottom, QColor("#1e1414"));
    painter.fillRect(QRect(bottom.left(), bottom.top(), bottom.width(), 1), QColor("#513a3a"));
}

// Recorta uno de los cuatro iconos dibujados en la franja inferior de chat_box.png y lo escala
// con transformación rápida para que el pixel-art se vea nítido en el botón.
QIcon chatButtonIcon(const QRect& crop) {
    const QPixmap sheet("assets/Menu/chat_box.png");
    if (sheet.isNull()) {
        return QIcon();
    }
    return QIcon(sheet.copy(crop).scaled(36, 28, Qt::KeepAspectRatio, Qt::FastTransformation));
}

QString chatColor(const ChatDTO& chat) {
    if (chat.isPrivate) {
        return "#ffd54f";
    }
    return "#ffffff";
}

QString zoneColor(MapZone zone) {
    switch (zone) {
        case MapZone::FARM:
            return "#74a848";
        case MapZone::CABIN:
            return "#8b5a2b";
        case MapZone::DUNGEON_LAND:
            return "#5a5a6a";
        case MapZone::COMMUNITY_CENTER_LAND:
            return "#c9a227";
        default:
            return "#9a9a9a";
    }
}

}  // namespace

HudWidget::HudWidget(QWidget* parent): QWidget(parent) {
    // Cuerpo del reloj: 71x59 escalado 4x. La flecha y los iconos se recortan aparte.
    setFixedSize(284, 236);
    setAttribute(Qt::WA_TranslucentBackground);
    setAutoFillBackground(false);
}

void HudWidget::setTime(uint8_t hour, uint8_t minute) {
    hour_ = hour;
    minute_ = minute;
    update();
}

void HudWidget::setData(uint16_t day, uint8_t hour, uint8_t minute, uint32_t gold, uint16_t energy,
                        uint16_t maxEnergy, uint16_t hp, uint16_t maxHp, uint8_t selectedSlot) {
    // Los snapshots llegan ~200 veces por segundo; repintar sin cambio hace que parpadee.
    if (day_ == day && hour_ == hour && minute_ == minute && gold_ == gold &&
        selectedSlot_ == selectedSlot) {
        return;
    }
    day_ = day;
    hour_ = hour;
    minute_ = minute;
    gold_ = gold;
    energy_ = energy;
    maxEnergy_ = maxEnergy;
    hp_ = hp;
    maxHp_ = maxHp;
    selectedSlot_ = selectedSlot;
    update();
}

void HudWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const QPixmap clock("assets/Menu/clock.png");
    if (clock.isNull()) {
        return;
    }
    constexpr int SCALE = 4;

    // Los dos huecos del centro (cols 29-40 y 53-64, rows 16-23) son transparentes:
    // los iconos tienen que dibujarse ANTES del cuerpo para verse a través de ellos.
    const auto drawIconBehind = [&](int srcX, int dstX) {
        painter.drawPixmap(dstX, 16 * SCALE,
                           clock.copy(srcX, 0, 12, 8)
                                   .scaled(12 * SCALE, 8 * SCALE, Qt::IgnoreAspectRatio,
                                           Qt::FastTransformation));
    };
    drawIconBehind(93, 29 * SCALE);
    drawIconBehind(106, 53 * SCALE);

    // Cuerpo del reloj (cols 0-70, rows 0-58) escalado 4x.
    painter.drawPixmap(
            0, 0,
            clock.copy(0, 0, 71, 59)
                    .scaled(71 * SCALE, 59 * SCALE, Qt::IgnoreAspectRatio, Qt::FastTransformation));

    // Flecha recortada (cols 72-79): se desplaza verticalmente con el avance del día.
    const int gameHour = hour_ < 6 ? hour_ + 24 : hour_;
    const float elapsed = static_cast<float>(gameHour - 6) + minute_ / 60.0F;
    const float progress = std::clamp(elapsed / 20.0F, 0.0F, 1.0F);
    const QPixmap needle =
            clock.copy(72, 0, 8, 12).scaled(32, 48, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    const int needleY = 8 + static_cast<int>(progress * (236 - 48 - 16));
    painter.drawPixmap(120, needleY, needle);

    const QFont font = UiTheme::font(15, true);
    painter.setFont(font);
    painter.setPen(QColor(70, 35, 10));
    // Barra superior: fecha.
    painter.drawText(QRect(56, 16, 224, 40), Qt::AlignCenter,
                     QString("Día %1 — Primavera").arg(day_));
    // Barra inferior: hora.
    painter.drawText(
            QRect(56, 104, 224, 64), Qt::AlignCenter,
            QString("%1:%2").arg(hour_, 2, 10, QChar('0')).arg(minute_, 2, 10, QChar('0')));

    // Contador de oro: 8 ranuras, un dígito por ranura (corrido una ranura a la derecha).
    const QString gold = QString("%1").arg(gold_).rightJustified(8, '0').right(8);
    const QFont goldFont = UiTheme::font(14, true);
    painter.setFont(goldFont);
    for (int i = 0; i < 8; ++i) {
        painter.drawText(QRect(32 + i * 27 + 4, 184, 24, 44), Qt::AlignCenter, gold.mid(i, 1));
    }
}

ChatOverlay::ChatOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Chat");
    setPopupTitle("Chat");
    titleLabel->setVisible(false);
    messageLabel->setVisible(false);
    chatBackground = QPixmap("assets/Menu/chat_box.png");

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
        button->setIcon(chatButtonIcon(crop));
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
                            .arg(chatColor(chat),
                                 QString::fromStdString(chat.senderName).toHtmlEscaped(),
                                 QString::fromStdString(chat.text).toHtmlEscaped()));
}

void ChatOverlay::focusInput() { input->setFocus(); }

void ChatOverlay::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    drawChatBackground(painter, chatBackground, rect());
}

ChestShopOverlay::ChestShopOverlay(QWidget* parent): GamePopup(parent) {
    titleLabel->setVisible(false);
    setWindowTitle("Carpintería de Robin");
    auto* layout = content;
    auto* title = new QLabel("Carpintería de Robin — Cofres", this);
    UiTheme::applyTitle(title, 18);
    layout->addWidget(title, 0, Qt::AlignCenter);
    auto* icon = new QLabel(this);
    icon->setPixmap(QPixmap("assets/Caverns/items and trap_animation/chest/chest_1.png")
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

MerchantShopOverlay::MerchantShopOverlay(QWidget* parent): GamePopup(parent) {
    titleLabel->setVisible(false);
    setWindowTitle("Comercio");
    auto* layout = content;
    title = new QLabel(this);
    UiTheme::applyTitle(title, 18);
    layout->addWidget(title, 0, Qt::AlignCenter);
    balance = new QLabel(this);
    layout->addWidget(balance);

    table = new QTableWidget(0, 3, this);
    UiTheme::applyField(table);
    table->setHorizontalHeaderLabels({"Producto", "Compra", "Venta"});
    table->horizontalHeader()->setStretchLastSection(false);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setMinimumHeight(220);
    layout->addWidget(table);

    quantity = new QSpinBox(this);
    quantity->setRange(1, 99);
    UiTheme::applyField(quantity);
    auto* form = new QFormLayout();
    form->addRow("Cantidad:", quantity);
    layout->addLayout(form);

    status = new QLabel(this);
    status->setWordWrap(true);
    status->setMinimumHeight(40);
    status->setTextFormat(Qt::PlainText);
    layout->addWidget(status);

    buy = new QPushButton("Comprar", this);
    UiTheme::applyButton(buy);
    sell = new QPushButton("Vender", this);
    UiTheme::applyButton(sell);
    auto* close = new QPushButton("Cerrar", this);
    UiTheme::applyButton(close);
    auto* buttons = new QHBoxLayout();
    buttons->addWidget(buy);
    buttons->addWidget(sell);
    buttons->addWidget(close);
    layout->addLayout(buttons);
    resize(620, 480);

    connect(table, &QTableWidget::itemSelectionChanged, this, [this] { updateControls(); });
    connect(quantity, QOverload<int>::of(&QSpinBox::valueChanged), this,
            [this](int) { updateControls(); });
    connect(buy, &QPushButton::clicked, this, [this] { trade("/comprar"); });
    connect(sell, &QPushButton::clicked, this, [this] { trade("/vender"); });
    connect(close, &QPushButton::clicked, this, &MerchantShopOverlay::closeRequested);
    updateControls();
}

void MerchantShopOverlay::begin(const QString& merchantName, uint32_t gold) {
    merchant_ = merchantName;
    gold_ = gold;
    waitingGreeting_ = true;
    rows_.clear();
    table->setRowCount(0);
    quantity->setValue(1);
    title->setText("Comercio de " + merchantName);
    status->setText("Consultando a " + merchantName + "...");
    updateControls();
}

void MerchantShopOverlay::setGold(uint32_t gold) {
    if (gold_ != gold) {
        gold_ = gold;
        updateControls();
    }
}

void MerchantShopOverlay::requestCatalog() { emit commandRequested("/consultar_catalogo"); }

const MerchantShopOverlay::Row* MerchantShopOverlay::selectedRow() const {
    const int row = table->currentRow();
    if (row < 0 || static_cast<std::size_t>(row) >= rows_.size() ||
        !table->item(row, 0)->isSelected()) {
        return nullptr;
    }
    return &rows_[static_cast<std::size_t>(row)];
}

void MerchantShopOverlay::fillTable(const QString& catalogText) {
    static const QRegularExpression line(
            QStringLiteral(R"(^- (\S+) \(([^)]*)\):(?: comprás a ([0-9]+) monedas?\.)?)"
                           R"((?: vendés a ([0-9]+) monedas?\.)?\s*$)"));
    const QString selectedKey = selectedRow() != nullptr ? selectedRow()->key : QString();
    rows_.clear();
    for (const QString& text: catalogText.split('\n')) {
        const auto match = line.match(text);
        if (!match.hasMatch()) {
            continue;
        }
        Row row;
        row.key = match.captured(1);
        row.name = match.captured(2);
        if (!match.captured(3).isEmpty()) {
            row.buyPrice = match.captured(3).toUInt();
        }
        if (!match.captured(4).isEmpty()) {
            row.sellPrice = match.captured(4).toUInt();
        }
        rows_.push_back(std::move(row));
    }
    table->setRowCount(static_cast<int>(rows_.size()));
    for (std::size_t i = 0; i < rows_.size(); ++i) {
        const Row& row = rows_[i];
        const int r = static_cast<int>(i);
        table->setItem(r, 0, new QTableWidgetItem(row.name));
        table->setItem(r, 1,
                       new QTableWidgetItem(row.buyPrice ? QString::number(*row.buyPrice) : "—"));
        table->setItem(r, 2,
                       new QTableWidgetItem(row.sellPrice ? QString::number(*row.sellPrice) : "—"));
        if (row.key == selectedKey) {
            table->selectRow(r);
        }
    }
    status->setText(rows_.empty() ? merchant_ + " no tiene productos hoy." :
                                    "Elegí un producto y la cantidad.");
}

void MerchantShopOverlay::updateControls() {
    balance->setText("Oro disponible: " + QString::number(gold_));
    const Row* row = selectedRow();
    const uint64_t qty = static_cast<uint64_t>(quantity->value());
    buy->setEnabled(row != nullptr && row->buyPrice.has_value() && qty * *row->buyPrice <= gold_);
    sell->setEnabled(row != nullptr && row->sellPrice.has_value());
}

void MerchantShopOverlay::trade(const QString& verb) {
    const Row* row = selectedRow();
    if (row == nullptr) {
        return;
    }
    status->setText("Esperando confirmación del servidor...");
    emit commandRequested(QString("%1 %2 %3").arg(verb, row->key).arg(quantity->value()));
}

void MerchantShopOverlay::handleChat(const ChatDTO& chat) {
    if (!isVisible() || !chat.isPrivate || chat.senderId != 0 ||
        (chat.senderName != merchant_.toStdString() && chat.senderName != "Sistema")) {
        return;
    }
    const QString text = QString::fromStdString(chat.text);
    if (waitingGreeting_) {
        if (text.startsWith("Hola, soy " + merchant_)) {
            waitingGreeting_ = false;
            requestCatalog();
        } else {
            // Fuera de alcance u otro rechazo: se muestra tal cual en vez de quedar esperando.
            status->setText(text);
        }
        return;
    }
    if (text.startsWith("Catálogo de " + merchant_ + ":")) {
        fillTable(text);
    } else if (text.startsWith("Compraste ") || text.startsWith("Vendiste ") ||
               text.startsWith("No se pudo ") || text.startsWith("No ") ||
               text.startsWith("Cantidad ") || text.startsWith("Ese ")) {
        status->setText(text);
    }
    updateControls();
}

MenuOverlay::MenuOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Menú");
    setPopupTitle("Menú");
    messageLabel->setVisible(false);

    auto* form = new QFormLayout();
    auto* previewRow = new QHBoxLayout();
    characterBox = createCharacterBox(CharacterAppearance{}, 144);
    previewRow->addWidget(characterBox, 0, Qt::AlignCenter);
    previewRow->addLayout(form);
    content->addLayout(previewRow);

    sound = new QSlider(Qt::Horizontal, this);
    UiTheme::applySlider(sound);
    sound->setRange(0, 100);
    music = new QSlider(Qt::Horizontal, this);
    UiTheme::applySlider(music);
    music->setRange(0, 100);
    form->addRow("Volumen de sonido", sound);
    form->addRow("Volumen de música", music);

    fullscreen = new QCheckBox("Pantalla completa", this);
    UiTheme::applyCheckBox(fullscreen);
    QSettings settings("StardewValley", "TP");
    fullscreen->setChecked(settings.value("fullscreen", true).toBool());
    form->addRow("Pantalla completa", fullscreen);

    maxPlayers = new QSpinBox(this);
    maxPlayers->setRange(2, 8);
    UiTheme::applyField(maxPlayers);
    maxPlayers->setValue(4);
    maxPlayers->setPrefix("Jugadores máx.: ");
    form->addRow("Nuevo tamaño", maxPlayers);

    convert = new QPushButton("Convertir a multiplayer", this);
    UiTheme::applyButton(convert);
    inviteLabel = new QLabel(this);
    inviteLabel->setVisible(false);
    auto* exit = new QPushButton("Salir de la partida", this);
    UiTheme::applyButton(exit);
    form->addRow(convert);
    form->addRow("Código de invitación", inviteLabel);
    form->addRow(exit);

    connect(convert, &QPushButton::clicked, this,
            [this]() { emit convertRequested(static_cast<uint8_t>(maxPlayers->value())); });
    connect(exit, &QPushButton::clicked, this, &MenuOverlay::exitRequested);
    connect(fullscreen, &QCheckBox::toggled, this, &MenuOverlay::fullscreenToggled);
    connect(sound, &QSlider::valueChanged, this,
            [this]() { emit volumesChanged(sound->value(), music->value()); });
    connect(music, &QSlider::valueChanged, this,
            [this]() { emit volumesChanged(sound->value(), music->value()); });
    resize(720, 480);
}

void MenuOverlay::setAppearance(const CharacterAppearance& appearance) {
    if (characterBox != nullptr) {
        qobject_cast<QLabel*>(characterBox)->setPixmap(characterPixmap(appearance, 144));
    }
}

void MenuOverlay::setAudioVolumes(int soundVolume, int musicVolume) {
    const QSignalBlocker soundBlocker(sound);
    const QSignalBlocker musicBlocker(music);
    sound->setValue(soundVolume);
    music->setValue(musicVolume);
}

void MenuOverlay::setGameInfo(const QString& inviteCode, bool multiplayer, bool owner) {
    convert->setVisible(owner);
    maxPlayers->setVisible(owner);
    convert->setEnabled(!multiplayer);
    maxPlayers->setEnabled(!multiplayer);
    inviteLabel->setVisible(multiplayer && !inviteCode.isEmpty());
    inviteLabel->setText(inviteCode);
}

MapOverlay::MapOverlay(QWidget* parent): QWidget(parent) {
    makePopup(this);
    setWindowTitle("Mapa general");
    setStyleSheet("background: #101018;");
    resize(640, 520);
}

void MapOverlay::setData(std::shared_ptr<const WorldMap> world, const Snapshot& snapshot) {
    world_ = std::move(world);
    snapshot_ = snapshot;
    update();
}

void MapOverlay::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.fillRect(rect(), QColor(16, 16, 24));
    if (!world_) {
        painter.drawText(rect(), Qt::AlignCenter, "Mapa no disponible");
        return;
    }

    int minX = 0, minY = 0, maxX = 1, maxY = 1;
    for (const Placement& p: world_->layout) {
        minX = std::min(minX, static_cast<int>(p.x));
        minY = std::min(minY, static_cast<int>(p.y));
        const Zone* zone = world_->findZone(p.zone, 0);
        if (zone != nullptr) {
            maxX = std::max(maxX, static_cast<int>(p.x + zone->width));
            maxY = std::max(maxY, static_cast<int>(p.y + zone->height));
        }
    }
    const float scale = std::min(static_cast<float>(width() - 40) / (maxX - minX),
                                 static_cast<float>(height() - 40) / (maxY - minY));
    const auto toX = [&](float x) { return 20 + (x - minX) * scale; };
    const auto toY = [&](float y) { return 20 + (y - minY) * scale; };

    for (const Placement& p: world_->layout) {
        const Zone* zone = world_->findZone(p.zone, 0);
        if (zone == nullptr) {
            continue;
        }
        const QRectF cell(toX(p.x), toY(p.y), zone->width * scale, zone->height * scale);
        painter.fillRect(cell, QColor(zoneColor(p.zone)));
        painter.drawRect(cell);
        painter.drawText(cell, Qt::AlignCenter, QString::fromStdString(zone->name));
    }

    painter.setBrush(Qt::white);
    for (const PlayerDTO& player: snapshot_.players) {
        const Placement* place = world_->findPlacement(static_cast<MapZone>(player.zone));
        float wx = PositionScale::toCells(player.x);
        float wy = PositionScale::toCells(player.y);
        if (place != nullptr) {
            wx += place->x;
            wy += place->y;
        }
        painter.drawEllipse(QPointF(toX(wx), toY(wy)), 4, 4);
        painter.drawText(QPointF(toX(wx) + 6, toY(wy)), QString::fromStdString(player.name));
    }
}

CommunityOverlay::CommunityOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Centro comunitario");
    setPopupTitle("Centro comunitario");
    messageLabel->setVisible(false);
    list = new QVBoxLayout();
    content->addLayout(list);

    auto* form = new QFormLayout();
    bundle = new QComboBox(this);
    // Pelea se completa con bajas y Dinero con monedas, así que sólo estos tres sets
    // aceptan ítems. El servidor es quien valida qué ítem y calidad corresponde.
    UiTheme::applyField(bundle);
    bundle->addItem("Cultivos", static_cast<uint8_t>(BundleId::CROPS));
    bundle->addItem("Metales", static_cast<uint8_t>(BundleId::METALS));
    bundle->addItem("Productos animales", static_cast<uint8_t>(BundleId::ANIMAL_PRODUCTS));
    slot = new QSpinBox(this);
    slot->setRange(1, 9);
    UiTheme::applyField(slot);
    quantity = new QSpinBox(this);
    quantity->setRange(1, 50);
    UiTheme::applyField(quantity);
    slotInfo = new QLabel(this);
    form->addRow("Set:", bundle);
    form->addRow("Slot:", slot);
    form->addRow("Cantidad:", quantity);
    form->addRow(slotInfo);
    content->addLayout(form);

    auto* donate = new QPushButton("Donar ítems", this);
    UiTheme::applyButton(donate);
    content->addWidget(donate);
    connect(donate, &QPushButton::clicked, this, [this]() {
        emit donateRequested(static_cast<uint8_t>(bundle->currentData().toUInt()),
                             static_cast<uint8_t>(slot->value() - 1),
                             static_cast<uint8_t>(quantity->value()));
    });
    connect(slot, QOverload<int>::of(&QSpinBox::valueChanged), this,
            &CommunityOverlay::refreshSlotInfo);

    auto* moneyRow = new QHBoxLayout();
    money = new QSpinBox(this);
    UiTheme::applyField(money);
    money->setRange(1, 100000);
    money->setValue(100);
    auto* donateMoney = new QPushButton("Donar monedas", this);
    UiTheme::applyButton(donateMoney);
    moneyRow->addWidget(money);
    moneyRow->addWidget(donateMoney);
    content->addLayout(moneyRow);
    connect(donateMoney, &QPushButton::clicked, this,
            [this]() { emit moneyRequested(static_cast<uint32_t>(money->value())); });

    refreshSlotInfo();
    resize(520, 560);
}

void CommunityOverlay::setBundles(const std::vector<BundleProgressDTO>& bundles) {
    while (list->count() > 0) {
        QLayoutItem* item = list->takeAt(0);
        delete item->widget();
        delete item;
    }
    const char* names[] = {"Cultivos", "Metales", "Productos animales", "Pelea", "Dinero"};
    for (uint8_t i = 0; i < BUNDLE_COUNT; ++i) {
        QString text = QString::fromStdString(names[i]);
        if (i < bundles.size()) {
            text += QString(" — %1/%2%3")
                            .arg(bundles[i].progress)
                            .arg(bundles[i].required)
                            .arg(bundles[i].completed ? " (completo)" : "");
        }
        list->addWidget(new QLabel(text, this));
    }
}

void CommunityOverlay::setInventory(const std::vector<ItemDTO>& inventory, uint32_t gold) {
    inventory_ = inventory;
    const int maxGold = static_cast<int>(std::min<uint32_t>(gold, 100000));
    money->setRange(1, std::max(1, maxGold));
    if (money->value() > money->maximum()) {
        money->setValue(money->maximum());
    }
    refreshSlotInfo();
}

void CommunityOverlay::refreshSlotInfo() {
    const uint8_t index = static_cast<uint8_t>(slot->value() - 1);
    const auto it =
            std::find_if(inventory_.begin(), inventory_.end(),
                         [index](const ItemDTO& candidate) { return candidate.slot == index; });
    const ItemDTO* item = it != inventory_.end() ? &(*it) : nullptr;
    if (item == nullptr) {
        slotInfo->setText(QString("Slot %1: vacío").arg(slot->value()));
        return;
    }
    slotInfo->setText(QString("Slot %1: ítem %2 x%3 (calidad %4)")
                              .arg(slot->value())
                              .arg(item->itemId)
                              .arg(item->count)
                              .arg(item->quality));
}

GiftComposeDialog::GiftComposeDialog(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Regalar");
    setPopupTitle("Regalar ítem");
    messageLabel->setVisible(false);

    auto* preview = new QHBoxLayout();
    icon_ = new QLabel(this);
    icon_->setFixedSize(56, 56);
    icon_->setAlignment(Qt::AlignCenter);
    detail_ = new QLabel(this);
    preview->addWidget(icon_);
    preview->addWidget(detail_, 1);
    content->addLayout(preview);

    auto* amount = new QHBoxLayout();
    amount->addWidget(new QLabel("Cantidad:", this));
    quantity_ = new QSpinBox(this);
    UiTheme::applyField(quantity_);
    amount->addWidget(quantity_, 1);
    content->addLayout(amount);

    auto* buttons = new QHBoxLayout();
    auto* send = new QPushButton("Regalar", this);
    UiTheme::applyButton(send);
    auto* cancel = new QPushButton("Cancelar", this);
    UiTheme::applyButton(cancel);
    buttons->addWidget(send);
    buttons->addWidget(cancel);
    content->addLayout(buttons);
    connect(send, &QPushButton::clicked, this, [this]() {
        emit confirmed(recipientId_, slot_, static_cast<uint8_t>(quantity_->value()));
    });
    connect(cancel, &QPushButton::clicked, this, &GiftComposeDialog::cancelled);
    resize(520, 360);
}

void GiftComposeDialog::begin(uint16_t recipientId, const QString& recipientName, uint8_t slot,
                              uint16_t itemId, uint8_t maxQuantity) {
    recipientId_ = recipientId;
    slot_ = slot;
    quantity_->setRange(1, std::max<uint8_t>(1, maxQuantity));
    quantity_->setValue(maxQuantity);
    icon_->setPixmap(
            ItemIcon::get(itemId).scaled(48, 48, Qt::KeepAspectRatio, Qt::FastTransformation));
    detail_->setText(QString("<b>%1</b><br>Slot %2 — hay %3 unidades")
                             .arg(recipientName)
                             .arg(slot + 1)
                             .arg(maxQuantity));
}

GiftDialog::GiftDialog(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Regalo");
    setPopupTitle("Nuevo regalo");
    icon_ = new QLabel(this);
    icon_->setFixedSize(56, 56);
    icon_->setAlignment(Qt::AlignCenter);
    content->addWidget(icon_, 0, Qt::AlignCenter);
    auto* buttons = new QHBoxLayout();
    auto* accept = new QPushButton("Aceptar", this);
    UiTheme::applyButton(accept);
    auto* reject = new QPushButton("Rechazar", this);
    UiTheme::applyButton(reject);
    buttons->addWidget(accept);
    buttons->addWidget(reject);
    content->addLayout(buttons);
    connect(accept, &QPushButton::clicked, this, [this]() { emit answered(currentId, true); });
    connect(reject, &QPushButton::clicked, this, [this]() { emit answered(currentId, false); });
    resize(480, 300);
}

void GiftDialog::setOffer(const GiftOfferDTO& offer) {
    currentId = offer.giftId;
    icon_->setPixmap(ItemIcon::get(offer.itemId)
                             .scaled(48, 48, Qt::KeepAspectRatio, Qt::FastTransformation));
    messageLabel->setText(QString("%1 te quiere regalar x%2")
                                  .arg(QString::fromStdString(offer.senderName))
                                  .arg(offer.quantity));
}

EndDayOverlay::EndDayOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Fin del día");
    setPopupTitle("Fin del día");
    accept = new QPushButton("OK", this);
    UiTheme::applyButton(accept);
    content->addWidget(accept);
    connect(accept, &QPushButton::clicked, this, &EndDayOverlay::accepted);
    resize(520, 240);
}

void EndDayOverlay::showDayEnd(uint16_t day) {
    messageLabel->setText(QString("El día terminó. ¿Continuar al Día %1?").arg(day));
    accept->setText("OK");
    show();
}

void EndDayOverlay::showVictory() {
    messageLabel->setText("¡Completaste el Centro Comunitario! ¡Ganaste!");
    accept->setText("Cerrar");
    show();
}

SleepOverlay::SleepOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Durmiendo");
    setPopupTitle("Durmiendo...");
    auto* wake = new QPushButton("Levantarme", this);
    UiTheme::applyButton(wake);
    content->addWidget(wake);
    connect(wake, &QPushButton::clicked, this, &SleepOverlay::wakeRequested);
    setCounts(1, 1);
    resize(480, 220);
}

void SleepOverlay::setCounts(int sleeping, int total) {
    messageLabel->setText(QString("Esperando a los demás jugadores...\nAcostados: %1/%2")
                                  .arg(sleeping)
                                  .arg(total));
}

DeathOverlay::DeathOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Caíste inconsciente");
    setPopupTitle("¡Caíste inconsciente!");
    UiTheme::applyTitle(titleLabel, 22);
    UiTheme::applyLabel(messageLabel, 14);

    respawn = new QPushButton("Reaparecer", this);
    respawn->setFixedSize(300, 60);
    respawn->setCursor(Qt::PointingHandCursor);
    UiTheme::applyButton(respawn, 16);

    content->addWidget(respawn, 0, Qt::AlignCenter);
    connect(respawn, &QPushButton::clicked, this, &DeathOverlay::respawnRequested);
    setMultiplayer(false);
    setFixedSize(760, 480);
}

void DeathOverlay::setMultiplayer(bool multiplayer) {
    if (multiplayer) {
        messageLabel->setText("Vas a reaparecer en la cama al empezar el próximo día, con la "
                              "mitad de vida y energía.\nLos demás jugadores pueden seguir "
                              "jugando.");
        respawn->setVisible(false);
    } else {
        messageLabel->setText("Podés reaparecer en la cama con la mitad de vida y energía.\n"
                              "Conservás tus ítems y tu oro.");
        respawn->setVisible(true);
    }
}

CheatPanel::CheatPanel(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Cheats");
    setPopupTitle("Cheats");
    messageLabel->setVisible(false);
    auto* grid = new QGridLayout();
    content->addLayout(grid);
    struct Entry {
        const char* label;
        CheatCode code;
        uint8_t bundle;
        int32_t amount;
    };
    const Entry entries[] = {
            {"Vida +100", CheatCode::SET_HEALTH, 0, 100},
            {"Energía +100", CheatCode::SET_ENERGY, 0, 100},
            {"+1000 oro", CheatCode::ADD_GOLD, 0, 1000},
            {"Bundle cultivos", CheatCode::COMPLETE_BUNDLE, 0, 0},
            {"Todos los bundles", CheatCode::COMPLETE_ALL_BUNDLES, 0, 0},
            {"Saltar nivel", CheatCode::NEXT_DUNGEON_LEVEL, 0, 0},
            {"Cuidar cultivos", CheatCode::CARE_ALL_CROPS, 0, 0},
            {"Cuidar animales", CheatCode::CARE_ALL_ANIMALS, 0, 0},
    };
    int row = 0;
    for (const Entry& entry: entries) {
        auto* button = new QPushButton(entry.label, this);
        UiTheme::applyButton(button);
        grid->addWidget(button, row / 2, row % 2);
        connect(button, &QPushButton::clicked, this, [this, entry]() {
            emit cheatRequested(static_cast<uint8_t>(entry.code), entry.bundle, entry.amount);
        });
        ++row;
    }
    resize(560, 400);
}

ChestOverlay::ChestOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Cofre");
    setPopupTitle("Cofre de la granja");
    messageLabel->setVisible(false);

    auto* grid = new QGridLayout();
    grid->setSpacing(3);
    for (uint8_t slot = 0; slot < 30; ++slot) {
        auto* label = new QLabel(this);
        label->setFixedSize(32, 32);
        label->setAlignment(Qt::AlignCenter);
        label->setStyleSheet("border: 1px solid #8b5a2b; background: rgba(0, 0, 0, 30);");
        label->setAcceptDrops(true);
        label->installEventFilter(this);
        slots_.push_back(label);
        grid->addWidget(label, slot / 6, slot % 6);
    }
    content->addLayout(grid);

    content->addWidget(new QLabel("Inventario (soltá aquí para retirar):", this));
    auto* playerGrid = new QGridLayout();
    for (uint8_t slot = 0; slot < 9; ++slot) {
        auto* label = new QLabel(this);
        label->setFixedSize(32, 32);
        label->setAlignment(Qt::AlignCenter);
        label->setStyleSheet("border: 1px solid #8b5a2b; background: rgba(0, 0, 0, 30);");
        label->setAcceptDrops(true);
        label->installEventFilter(this);
        playerSlots_.push_back(label);
        playerGrid->addWidget(label, 0, slot);
    }
    content->addLayout(playerGrid);

    auto* buttons = new QHBoxLayout();
    auto* close = new QPushButton("Cerrar", this);
    UiTheme::applyButton(close);
    buttons->addWidget(close);
    content->addLayout(buttons);
    connect(close, &QPushButton::clicked, this, &ChestOverlay::closeRequested);
    resize(360, 340);
}

void ChestOverlay::begin(uint16_t chestId, const std::vector<ItemDTO>& chestItems,
                         const std::vector<ItemDTO>& playerItems) {
    chestId_ = chestId;
    refresh(chestItems, playerItems);
}

void ChestOverlay::refresh(const std::vector<ItemDTO>& chestItems,
                           const std::vector<ItemDTO>& playerItems) {
    chestItems_ = chestItems;
    playerItems_ = playerItems;
    refreshGrid();
    refreshPlayerGrid();
}

int ChestOverlay::labelSlot(const std::vector<QLabel*>& labels, QLabel* label) {
    if (label == nullptr) {
        return -1;
    }
    const auto it = std::find(labels.begin(), labels.end(), label);
    return it != labels.end() ? static_cast<int>(it - labels.begin()) : -1;
}

void ChestOverlay::refreshGrid() {
    for (std::size_t slot = 0; slot < slots_.size(); ++slot) {
        QLabel* label = slots_[slot];
        label->clear();
        const auto it = std::find_if(
                chestItems_.begin(), chestItems_.end(),
                [slot](const ItemDTO& item) { return item.slot == static_cast<uint8_t>(slot); });
        if (it != chestItems_.end()) {
            label->setPixmap(HotbarIcon::withCount(ItemIcon::get(it->itemId), it->count));
        }
    }
}

void ChestOverlay::refreshPlayerGrid() {
    for (std::size_t slot = 0; slot < playerSlots_.size(); ++slot) {
        QLabel* label = playerSlots_[slot];
        label->clear();
        const auto it = std::find_if(
                playerItems_.begin(), playerItems_.end(),
                [slot](const ItemDTO& item) { return item.slot == static_cast<uint8_t>(slot); });
        if (it != playerItems_.end()) {
            label->setPixmap(HotbarIcon::withCount(ItemIcon::get(it->itemId), it->count));
        }
    }
}

void ChestOverlay::dragEnterEvent(QDragEnterEvent* event) {
    const QMimeData* mime = event->mimeData();
    if (mime->hasFormat(QStringLiteral("application/x-tp-slot")) ||
        mime->hasFormat(QStringLiteral("application/x-tp-chest-slot"))) {
        event->acceptProposedAction();
    }
}

void ChestOverlay::dropEvent(QDropEvent* event) {
    handleDrop(event, qobject_cast<QLabel*>(childAt(event->position().toPoint())));
}

void ChestOverlay::handleDrop(QDropEvent* event, QLabel* target) {
    const QMimeData* mime = event->mimeData();
    const int chestSlot = labelSlot(slots_, target);
    const int playerSlot = labelSlot(playerSlots_, target);

    if (chestSlot >= 0 && mime->hasFormat(QStringLiteral("application/x-tp-slot"))) {
        bool ok = false;
        const int fromSlot = mime->data(QStringLiteral("application/x-tp-slot")).toInt(&ok);
        if (ok && fromSlot >= 0 && fromSlot < 9) {
            const auto it = std::find_if(playerItems_.begin(), playerItems_.end(),
                                         [fromSlot](const ItemDTO& item) {
                                             return item.slot == static_cast<uint8_t>(fromSlot);
                                         });
            if (it != playerItems_.end()) {
                const uint8_t quantity = it->count;
                emit transferRequested(chestId_, static_cast<uint8_t>(fromSlot),
                                       static_cast<uint8_t>(chestSlot), quantity, 0);
            }
        }
    } else if (playerSlot >= 0 && mime->hasFormat(QStringLiteral("application/x-tp-chest-slot"))) {
        const auto parts = mime->data(QStringLiteral("application/x-tp-chest-slot")).split(':');
        if (parts.size() == 3) {
            bool okSlot = false;
            bool okCount = false;
            const int fromChestSlot = parts[1].toInt(&okSlot);
            const int count = parts[2].toInt(&okCount);
            if (okSlot && okCount && fromChestSlot >= 0 && fromChestSlot < 30) {
                emit transferRequested(chestId_, static_cast<uint8_t>(playerSlot),
                                       static_cast<uint8_t>(fromChestSlot),
                                       static_cast<uint8_t>(std::min(count, 50)), 1);
            }
        }
    }
    event->acceptProposedAction();
}

bool ChestOverlay::eventFilter(QObject* watched, QEvent* event) {
    QLabel* label = qobject_cast<QLabel*>(watched);
    const int chestSlot = labelSlot(slots_, label);
    const int playerSlot = labelSlot(playerSlots_, label);
    if (chestSlot < 0 && playerSlot < 0) {
        return false;
    }
    if (event->type() == QEvent::DragEnter) {
        dragEnterEvent(static_cast<QDragEnterEvent*>(event));
        return true;
    }
    if (event->type() == QEvent::Drop) {
        handleDrop(static_cast<QDropEvent*>(event), label);
        return true;
    }
    if (event->type() == QEvent::MouseButtonPress) {
        dragOrigin_ = static_cast<QMouseEvent*>(event)->pos();
        return true;
    }
    if (event->type() == QEvent::MouseButtonRelease) {
        dragOrigin_.reset();
        return true;
    }
    if (event->type() != QEvent::MouseMove || !dragOrigin_.has_value()) {
        return false;
    }

    auto* mouse = static_cast<QMouseEvent*>(event);
    if (!(mouse->buttons() & Qt::LeftButton) ||
        (mouse->pos() - *dragOrigin_).manhattanLength() < QApplication::startDragDistance()) {
        return true;
    }
    dragOrigin_.reset();

    const bool fromChest = chestSlot >= 0;
    const uint8_t slot = static_cast<uint8_t>(fromChest ? chestSlot : playerSlot);
    const auto& items = fromChest ? chestItems_ : playerItems_;
    const auto it = std::find_if(items.begin(), items.end(),
                                 [slot](const ItemDTO& item) { return item.slot == slot; });
    if (it == items.end()) {
        return true;
    }
    auto* drag = new QDrag(label);
    auto* mime = new QMimeData();
    if (fromChest) {
        mime->setData(QStringLiteral("application/x-tp-chest-slot"),
                      QStringLiteral("%1:%2:%3").arg(chestId_).arg(slot).arg(it->count).toUtf8());
    } else {
        mime->setData(QStringLiteral("application/x-tp-slot"), QByteArray::number(slot));
    }
    drag->setMimeData(mime);
    drag->setPixmap(HotbarIcon::withCount(ItemIcon::get(it->itemId), it->count));
    drag->exec(Qt::CopyAction);
    return true;
}
