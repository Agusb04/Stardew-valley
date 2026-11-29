#include "MerchantShopOverlay.h"

#include <QFormLayout>
#include <QHeaderView>
#include <QTableWidget>
#include <utility>

#include "render/sprites/ItemIcon.h"
#include "ui/widgets/UiTheme.h"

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
    table->horizontalHeader()->setFixedHeight(44);
    table->horizontalHeader()->setStyleSheet(UiTheme::tableHeaderStyle());
    table->horizontalHeader()->setMinimumSectionSize(110);
    table->horizontalHeader()->setStretchLastSection(false);
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setIconSize(QSize(22, 22));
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
            QStringLiteral(R"(^- (\S+) \(([^)]*)\) #([0-9]+):(?: comprás a ([0-9]+) monedas?\.)?)"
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
        row.itemId = static_cast<uint16_t>(match.captured(3).toUInt());
        if (!match.captured(4).isEmpty()) {
            row.buyPrice = match.captured(4).toUInt();
        }
        if (!match.captured(5).isEmpty()) {
            row.sellPrice = match.captured(5).toUInt();
        }
        rows_.push_back(std::move(row));
    }
    table->setRowCount(static_cast<int>(rows_.size()));
    for (std::size_t i = 0; i < rows_.size(); ++i) {
        const Row& row = rows_[i];
        const int r = static_cast<int>(i);
        auto* nameItem = new QTableWidgetItem(row.name);
        nameItem->setIcon(QIcon(ItemIcon::get(row.itemId)));
        table->setItem(r, 0, nameItem);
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
