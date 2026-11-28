#include "CommunityOverlay.h"

#include <QFormLayout>
#include <algorithm>
#include <vector>

#include "common/constants/model/BundleId.h"
#include "ui/utils/UiTheme.h"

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
