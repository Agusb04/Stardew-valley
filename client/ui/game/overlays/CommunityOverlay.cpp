#include "CommunityOverlay.h"

#include <QComboBox>
#include <QFormLayout>
#include <QIcon>
#include <QProgressBar>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStringList>
#include <QVariant>
#include <algorithm>
#include <iterator>
#include <vector>

#include "common/constants/model/BundleId.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/QualityLevel.h"
#include "render/sprites/ItemIcon.h"
#include "ui/widgets/UiTheme.h"

namespace {

constexpr int AMOUNT_ROLE = Qt::UserRole + 1;
constexpr uint32_t MAX_MONEY_DONATION = 100000;
const char* const BUNDLE_NAMES[] = {"Cultivos", "Metales", "Productos animales", "Pelea", "Dinero"};

QString itemName(uint16_t id) {
    switch (static_cast<ItemId>(id)) {
        case ItemId::COAL:
            return "Carbón";
        case ItemId::LAPIS:
            return "Lapislázuli";
        case ItemId::SILVER:
            return "Plata";
        case ItemId::GOLD:
            return "Oro";
        case ItemId::STRAWBERRY:
            return "Frutilla";
        case ItemId::GREEN_ONION:
            return "Cebolla de verdeo";
        case ItemId::POTATO:
            return "Papa";
        case ItemId::PUMPKIN:
            return "Calabaza";
        case ItemId::MILK:
            return "Leche";
        case ItemId::EGG:
            return "Huevo";
        default:
            return QString("Ítem %1").arg(id);
    }
}

QString qualityName(uint8_t quality) {
    switch (static_cast<QualityLevel>(quality)) {
        case QualityLevel::BASE:
            return "Base";
        case QualityLevel::GOOD:
            return "Buena";
        case QualityLevel::EXCELLENT:
            return "Excelente";
        case QualityLevel::INCREDIBLE:
            return "Increíble";
        case QualityLevel::PERFECT:
            return "Perfecta";
    }
    return "Desconocida";
}

const BundleProgressDTO* findBundle(const std::vector<BundleProgressDTO>& bundles, uint8_t id) {
    const auto it = std::find_if(bundles.begin(), bundles.end(),
                                 [id](const auto& candidate) { return candidate.id == id; });
    return it == bundles.end() ? nullptr : &*it;
}

int acceptedQuantity(const BundleProgressDTO& state, const ItemDTO& item) {
    if (state.completed) {
        return 0;
    }
    // Mismo criterio que CommunityCenter::acceptedItemQuantity. El servidor vuelve a validar
    // la donación al recibirla (el inventario puede haber cambiado mientras se enviaba).
    const auto it =
            std::find_if(state.requirements.begin(), state.requirements.end(),
                         [&item](const BundleRequirementDTO& req) {
                             return req.itemId == item.itemId && item.quality >= req.minimumQuality;
                         });
    if (it == state.requirements.end()) {
        return 0;
    }
    return std::min<int>(item.count, std::max(0, it->required - it->donated));
}

bool sameInventory(const std::vector<ItemDTO>& first, const std::vector<ItemDTO>& second) {
    return first.size() == second.size() &&
           std::equal(first.begin(), first.end(), second.begin(),
                      [](const ItemDTO& a, const ItemDTO& b) {
                          return a.slot == b.slot && a.itemId == b.itemId && a.count == b.count &&
                                 a.quality == b.quality;
                      });
}

}  // namespace

CommunityOverlay::CommunityOverlay(QWidget* parent): GamePopup(parent) {
    setWindowTitle("Centro comunitario");
    setPopupTitle("Centro comunitario");
    messageLabel->setVisible(false);

    bundle = new QComboBox(this);
    UiTheme::applyField(bundle);
    for (uint8_t i = 0; i < BUNDLE_COUNT; ++i) {
        bundle->addItem(BUNDLE_NAMES[i], i);
    }
    content->addWidget(new QLabel("Elegí un bundle", this));
    content->addWidget(bundle);

    progress = new QProgressBar(this);
    progress->setRange(0, 100);
    progress->setStyleSheet("QProgressBar { background: #fff8e7; border: 1px solid #8b5a2b; "
                            "border-radius: 6px; text-align: center; color: #452b18; } "
                            "QProgressBar::chunk { background: #d6a54a; border-radius: 5px; }");
    content->addWidget(progress);
    requirements = new QLabel(this);
    requirements->setWordWrap(true);
    UiTheme::applyLabel(requirements, 14);
    content->addWidget(requirements);

    itemPanel = new QWidget(this);
    auto* form = new QFormLayout(itemPanel);
    form->setContentsMargins(0, 0, 0, 0);
    item = new QComboBox(itemPanel);
    item->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    item->setMinimumContentsLength(26);
    UiTheme::applyField(item);
    quantity = new QSpinBox(itemPanel);
    UiTheme::applyField(quantity);
    donate = new QPushButton("Donar ítems", itemPanel);
    UiTheme::applyButton(donate);
    form->addRow("Ítem:", item);
    form->addRow("Cantidad:", quantity);
    form->addRow(donate);
    content->addWidget(itemPanel);

    moneyPanel = new QWidget(this);
    auto* moneyRow = new QHBoxLayout(moneyPanel);
    moneyRow->setContentsMargins(0, 0, 0, 0);
    money = new QSpinBox(moneyPanel);
    UiTheme::applyField(money);
    money->setRange(0, static_cast<int>(MAX_MONEY_DONATION));
    money->setValue(100);
    donateMoney = new QPushButton("Donar monedas", moneyPanel);
    UiTheme::applyButton(donateMoney);
    moneyRow->addWidget(money);
    moneyRow->addWidget(donateMoney);
    content->addWidget(moneyPanel);

    connect(bundle, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &CommunityOverlay::refreshSelection);
    connect(item, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            &CommunityOverlay::refreshQuantity);
    connect(donate, &QPushButton::clicked, this, [this]() {
        if (item->currentIndex() >= 0 && quantity->value() > 0) {
            emit donateRequested(static_cast<uint8_t>(bundle->currentData().toUInt()),
                                 static_cast<uint8_t>(item->currentData().toUInt()),
                                 static_cast<uint8_t>(quantity->value()));
        }
    });
    connect(donateMoney, &QPushButton::clicked, this, [this]() {
        if (money->value() > 0) {
            emit moneyRequested(static_cast<uint32_t>(money->value()));
        }
    });
    content->addStretch();
    refreshSelection();
    resize(580, 540);
}

const BundleProgressDTO* CommunityOverlay::selectedBundle() const {
    return findBundle(bundles_, static_cast<uint8_t>(bundle->currentData().toUInt()));
}

void CommunityOverlay::setBundles(const std::vector<BundleProgressDTO>& bundles) {
    if (bundles_ == bundles) {
        return;
    }
    bundles_ = bundles;
    const QSignalBlocker blocker(bundle);
    for (uint8_t i = 0; i < BUNDLE_COUNT; ++i) {
        const BundleProgressDTO* state = findBundle(bundles_, i);
        QString name = QString::fromUtf8(BUNDLE_NAMES[i]);
        if (state != nullptr) {
            name += QString(" — %1/%2%3")
                            .arg(state->progress)
                            .arg(state->required)
                            .arg(state->completed ? " (completo)" : "");
        }
        bundle->setItemText(i, name);
    }
    refreshSelection();
}

void CommunityOverlay::setInventory(const std::vector<ItemDTO>& inventory, uint32_t gold) {
    if (gold_ == gold && sameInventory(inventory_, inventory)) {
        return;
    }
    inventory_ = inventory;
    gold_ = gold;
    refreshSelection();
}

void CommunityOverlay::refreshSelection() {
    const BundleProgressDTO* state = selectedBundle();
    const auto id = static_cast<BundleId>(bundle->currentData().toUInt());
    const bool acceptsItems = id != BundleId::COMBAT && id != BundleId::MONEY;
    itemPanel->setVisible(acceptsItems);
    moneyPanel->setVisible(id == BundleId::MONEY);

    if (state == nullptr) {
        progress->setValue(0);
        progress->setFormat("Sin datos");
        requirements->setText("Esperando el progreso del centro comunitario...");
    } else {
        const int percent = state->required == 0 ?
                                    0 :
                                    static_cast<int>(std::min(
                                            100.0, 100.0 * state->progress / state->required));
        progress->setValue(state->completed ? 100 : percent);
        progress->setFormat(QString("%1 / %2%3")
                                    .arg(state->progress)
                                    .arg(state->required)
                                    .arg(state->completed ? " — Completo" : ""));
        QStringList lines;
        std::transform(state->requirements.begin(), state->requirements.end(),
                       std::back_inserter(lines), [](const BundleRequirementDTO& req) {
                           return QString("%1 %2 — %3/%4 · Calidad mínima: %5")
                                   .arg(req.donated >= req.required ? "[Listo]" : "[Pendiente]",
                                        itemName(req.itemId))
                                   .arg(req.donated)
                                   .arg(req.required)
                                   .arg(qualityName(req.minimumQuality));
                       });
        if (id == BundleId::COMBAT) {
            lines.append("Se completa jugando en la mazmorra:");
            lines.append("• Eliminar esqueletos en niveles consecutivos.");
            lines.append("• Eliminar una pareja de vampiros.");
            lines.append("• Eliminar orcos de una misma horda.");
            lines.append("• Superar un nivel con calaveras sin recibir daño.");
        } else if (id == BundleId::MONEY) {
            lines.append(QString("Monedas disponibles: %1").arg(gold_));
        }
        requirements->setText(lines.join('\n'));
    }

    const QVariant previous = item->currentData();
    const QSignalBlocker blocker(item);
    item->clear();
    if (state != nullptr && acceptsItems) {
        for (const ItemDTO& candidate: inventory_) {
            const int accepted = acceptedQuantity(*state, candidate);
            if (accepted > 0) {
                item->addItem(QIcon(ItemIcon::get(candidate.itemId)),
                              QString("%1 x%2 · %3 (slot %4)")
                                      .arg(itemName(candidate.itemId))
                                      .arg(candidate.count)
                                      .arg(qualityName(candidate.quality))
                                      .arg(candidate.slot + 1),
                              candidate.slot);
                item->setItemData(item->count() - 1, accepted, AMOUNT_ROLE);
            }
        }
    }
    const int oldIndex = previous.isValid() ? item->findData(previous) : -1;
    item->setCurrentIndex(oldIndex >= 0 ? oldIndex : (item->count() > 0 ? 0 : -1));
    item->setPlaceholderText("No tenés ítems válidos pendientes");
    item->setEnabled(item->count() > 0);
    refreshQuantity();

    const uint32_t remaining = state != nullptr && id == BundleId::MONEY && !state->completed &&
                                               state->required > state->progress ?
                                       state->required - state->progress :
                                       0;
    const int maxGold = static_cast<int>(std::min({gold_, remaining, MAX_MONEY_DONATION}));
    const int previousMoney = money->value();
    money->setRange(maxGold > 0 ? 1 : 0, maxGold);
    if (maxGold > 0 && previousMoney == 0) {
        money->setValue(std::min(100, maxGold));
    }
    money->setEnabled(maxGold > 0);
    donateMoney->setEnabled(maxGold > 0);
}

void CommunityOverlay::refreshQuantity() {
    const int maximum = item->currentData(AMOUNT_ROLE).toInt();
    quantity->setRange(maximum > 0 ? 1 : 0, maximum);
    quantity->setEnabled(maximum > 0);
    donate->setEnabled(maximum > 0);
}
