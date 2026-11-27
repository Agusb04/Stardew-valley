#include "InGameScreen.h"

#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QImage>
#include <QKeyEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QPixmap>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>
#include <vector>

#include "GiftToast.h"
#include "HotbarIcon.h"
#include "ItemIcon.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/Direction.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/PlayerState.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/constants/model/Tools.h"
#include "common/snapshots/PositionScale.h"
#include "ui/utils/UiTheme.h"
#include "ui/utils/WoodPanel.h"

namespace {

// El DTO prioriza los estados transitorios (atacar, minar...) sobre el estado vital, así que
// también miramos vida/energía: cualquiera en 0 significa que el jugador cayó inconsciente.
bool sameAppearance(const CharacterAppearance& a, const CharacterAppearance& b) {
    return a.skinIndex == b.skinIndex && a.hairIndex == b.hairIndex &&
           a.hairColorIndex == b.hairColorIndex && a.shirtIndex == b.shirtIndex &&
           a.pantsIndex == b.pantsIndex && a.hatIndex == b.hatIndex &&
           a.accessoryIndex == b.accessoryIndex;
}

bool isUnconscious(const PlayerDTO& player) {
    return static_cast<PlayerState>(player.state) == PlayerState::UNCONSCIOUS || player.hp == 0 ||
           player.energy == 0;
}

std::optional<Direction> directionForKey(int key) {
    switch (key) {
        case Qt::Key_W:
        case Qt::Key_Up:
            return Direction::UP;
        case Qt::Key_S:
        case Qt::Key_Down:
            return Direction::DOWN;
        case Qt::Key_A:
        case Qt::Key_Left:
            return Direction::LEFT;
        case Qt::Key_D:
        case Qt::Key_Right:
            return Direction::RIGHT;
        default:
            return std::nullopt;
    }
}

// La dirección que gana es la de la tecla apretada más recientemente. El protocolo manda una
// sola dirección por comando, así que no hay movimiento diagonal: elegir por orden fijo hacía
// que soltar una tecla redirigiera al jugador de golpe.
std::optional<Direction> activeDirection(const QList<int>& pressedKeys) {
    std::optional<Direction> result;
    if (std::any_of(pressedKeys.crbegin(), pressedKeys.crend(), [&result](int key) {
            result = directionForKey(key);
            return result.has_value();
        })) {
        return result;
    }
    return std::nullopt;
}

std::optional<Tools> toolForItem(uint16_t itemId) {
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::PICKAXE:
            return Tools::PICKAXE;
        case ItemId::WATERING_CAN:
            return Tools::WATERING_CAN;
        case ItemId::SHOVEL:
            return Tools::SHOVEL;
        case ItemId::SWORD:
            return Tools::SWORD;
        default:
            return std::nullopt;
    }
}

std::optional<uint8_t> cropForSeed(uint16_t itemId) {
    switch (static_cast<ItemId>(itemId)) {
        case ItemId::STRAWBERRY_SEED:
            return static_cast<uint8_t>(CropSpecies::STRAWBERRY);
        case ItemId::GREEN_ONION_SEED:
            return static_cast<uint8_t>(CropSpecies::GREEN_ONION);
        case ItemId::POTATO_SEED:
            return static_cast<uint8_t>(CropSpecies::POTATO);
        case ItemId::PUMPKIN_SEED:
            return static_cast<uint8_t>(CropSpecies::PUMPKIN);
        default:
            return std::nullopt;
    }
}

// Decoraciones y animales (que se colocan en la granja igual que un mueble).
// Cofres, muebles y animales se colocan; herramientas, cama, semillas y mineral no.
bool isDecoration(uint16_t itemId) {
    return (itemId >= static_cast<uint16_t>(ItemId::CHEST) &&
            itemId <= static_cast<uint16_t>(ItemId::FENCE)) ||
           itemId == static_cast<uint16_t>(ItemId::COW) ||
           itemId == static_cast<uint16_t>(ItemId::CHICKEN);
}

// El inventario ya apila por material en el servidor; acá lo hacemos visible.
QPixmap hotbarIcon(uint16_t itemId, uint8_t count) {
    return HotbarIcon::withCount(ItemIcon::get(itemId), count);
}

}  // namespace

InGameScreen::InGameScreen(QWidget* parent):
        BaseScreen(parent), statusLabel(new QLabel(this)), gameView(new GameView(this)) {
    // --- HUD superior ---
    dayLabel = new QLabel("Día 1 — 06:00", this);
    goldLabel = new QLabel("Oro: 0", this);
    energyLabel = new QLabel("Energía: 0/0", this);
    healthLabel = new QLabel("Vida: 0/0", this);
    slotLabel = new QLabel("Slot: 1", this);
    nameLabel = new QLabel("", this);
    leaveButton = new QPushButton("Salir", this);
    leaveButton->setVisible(false);

    const QString hudStyle = QString("padding: 4px; color: white; background: #202020; %1")
                                     .arg(UiTheme::fontDeclaration(13));
    dayLabel->setStyleSheet(hudStyle);
    goldLabel->setStyleSheet(hudStyle);
    energyLabel->setStyleSheet(hudStyle);
    healthLabel->setStyleSheet(hudStyle);
    slotLabel->setStyleSheet(hudStyle);
    nameLabel->setStyleSheet(hudStyle);
    leaveButton->setStyleSheet(QString("padding: 4px; color: white; background: #8B0000; %1")
                                       .arg(UiTheme::fontDeclaration(13, true)));

    auto* hudLayout = new QHBoxLayout();
    hudLayout->setContentsMargins(4, 0, 4, 0);
    hudLayout->setSpacing(8);
    hudLayout->addWidget(dayLabel);
    hudLayout->addWidget(goldLabel);
    hudLayout->addWidget(energyLabel);
    hudLayout->addWidget(healthLabel);
    hudLayout->addWidget(nameLabel);
    hudLayout->addStretch();
    hudLayout->addWidget(slotLabel);
    hudLayout->addWidget(leaveButton);

    for (QLabel* label: {dayLabel, goldLabel, energyLabel, healthLabel, slotLabel, nameLabel}) {
        label->setVisible(false);
    }

    // Layout principal: HUD arriba, GameView abajo
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addLayout(hudLayout);
    // Errores (mapa no encontrado, fallo de SDL...): solo se ve cuando hay un mensaje.
    statusLabel->setStyleSheet(QString("padding: 4px; color: white; background: #8B0000; %1")
                                       .arg(UiTheme::fontDeclaration(13)));
    statusLabel->setWordWrap(true);
    statusLabel->hide();
    mainLayout->addWidget(statusLabel);
    mainLayout->addWidget(gameView, 1);

    // Hotbar (9 slots) sobre el mismo panel de madera que el resto de la UI.
    hotbarPanel = new WoodPanel(this);
    hotbarPanel->setInnerOnly(true);
    hotbarPanel->setFixedSize(560, 84);
    auto* hotbarLayout = new QHBoxLayout(hotbarPanel);
    hotbarLayout->setContentsMargins(28, 18, 28, 18);
    hotbarLayout->setSpacing(6);
    for (int i = 0; i < 9; ++i) {
        auto* slot = new QLabel(hotbarPanel);
        slot->setFixedSize(44, 44);
        slot->setStyleSheet(QString("background: rgba(255, 238, 200, 220); "
                                    "border: 2px solid #8b5a2b; border-radius: 6px; "
                                    "color: #5a2a12; %1")
                                    .arg(UiTheme::fontDeclaration(13, true)));
        slot->setAlignment(Qt::AlignCenter);
        slot->setAcceptDrops(true);
        slot->setText(QString::number(i + 1));
        hotbarLayout->addWidget(slot);
        hotbarSlots.push_back(slot);
        slot->installEventFilter(this);
    }
    // No va en el layout: el GameView con stretch lo terminaba tapando. Se ubica en resizeEvent.

    // Timer de movimiento
    moveTimer = new QTimer(this);
    moveTimer->setInterval(25);
    connect(moveTimer, &QTimer::timeout, this, &InGameScreen::sendMovement);

    setFocusPolicy(Qt::StrongFocus);
    connect(gameView, &GameView::errorOccurred, this, &InGameScreen::setStatus);
    connect(leaveButton, &QPushButton::clicked, this, [this]() { emit leaveRequested(); });
    gameView->bindState(state_);
    connect(gameView, &GameView::tileHovered, this, &InGameScreen::onTileHovered);
    connect(gameView, &GameView::tileClicked, this, &InGameScreen::onTileClicked);
    connect(gameView, &GameView::slotScrolled, this, &InGameScreen::onSlotScrolled);
    connect(gameView, &GameView::itemDropped, this, [this](uint8_t slot, uint16_t x, uint16_t y) {
        const ItemDTO* item = state_.itemInSlot(slot);
        if (item != nullptr && isDecoration(item->itemId)) {
            emit decorationRequested(slot, x, y);
        }
    });

    chatOverlay = new ChatOverlay(this);
    chestShop = new ChestShopOverlay(this);
    chestOverlay = new ChestOverlay(this);
    merchantShop = new MerchantShopOverlay(this);
    menuOverlay = new MenuOverlay(this);
    mapOverlay = new MapOverlay(this);
    communityOverlay = new CommunityOverlay(this);
    giftCompose = new GiftComposeDialog(this);
    giftDialog = new GiftDialog(this);
    endDayOverlay = new EndDayOverlay(this);
    sleepOverlay = new SleepOverlay(this);
    connect(sleepOverlay, &SleepOverlay::wakeRequested, this, &InGameScreen::closeTopOverlay);
    deathOverlay = new DeathOverlay(this);
    cheatPanel = new CheatPanel(this);

    // Velo que tapa el mapa mientras el jugador está inconsciente. El popup de DeathOverlay es
    // una ventana separada, así que queda por encima de este widget.
    deathDim = new QWidget(this);
    deathDim->setAttribute(Qt::WA_StyledBackground, true);
    deathDim->setStyleSheet("background: rgb(0, 0, 0);");
    deathDim->hide();

    connect(chatOverlay, &ChatOverlay::messageSubmitted, this, &InGameScreen::chatSubmitted);
    connect(chestShop, &ChestShopOverlay::commandRequested, this, &InGameScreen::chatSubmitted);
    connect(chestShop, &ChestShopOverlay::closeRequested, this, &InGameScreen::closeTopOverlay);
    connect(chestShop, &ChestShopOverlay::refreshRequested, this, &InGameScreen::openChestShop);
    connect(chestOverlay, &ChestOverlay::transferRequested, this, &InGameScreen::chestRequested);
    connect(chestOverlay, &ChestOverlay::closeRequested, this, &InGameScreen::closeTopOverlay);
    connect(merchantShop, &MerchantShopOverlay::commandRequested, this,
            &InGameScreen::chatSubmitted);
    connect(merchantShop, &MerchantShopOverlay::closeRequested, this,
            &InGameScreen::closeTopOverlay);
    connect(menuOverlay, &MenuOverlay::convertRequested, this, &InGameScreen::convertRequested);
    connect(menuOverlay, &MenuOverlay::exitRequested, this, &InGameScreen::exitRequested);
    connect(menuOverlay, &MenuOverlay::volumesChanged, this, &InGameScreen::volumesChanged);
    connect(menuOverlay, &MenuOverlay::fullscreenToggled, this, &InGameScreen::fullscreenToggled);
    connect(communityOverlay, &CommunityOverlay::donateRequested, this,
            &InGameScreen::donateRequested);
    connect(communityOverlay, &CommunityOverlay::moneyRequested, this,
            &InGameScreen::moneyRequested);
    connect(giftCompose, &GiftComposeDialog::confirmed, this,
            [this](uint16_t recipientId, uint8_t slot, uint8_t quantity) {
                closeTopOverlay();
                emit giftRequested(recipientId, slot, quantity);
            });
    connect(giftCompose, &GiftComposeDialog::cancelled, this, [this]() { closeTopOverlay(); });
    connect(giftDialog, &GiftDialog::answered, this, [this](uint32_t giftId, bool accept) {
        closeTopOverlay();
        emit giftAnswered(giftId, accept);
    });
    connect(endDayOverlay, &EndDayOverlay::accepted, this, &InGameScreen::onEndDayAccepted);
    connect(deathOverlay, &DeathOverlay::respawnRequested, this, &InGameScreen::respawnRequested);
    connect(cheatPanel, &CheatPanel::cheatRequested, this, &InGameScreen::cheatRequested);
}

bool InGameScreen::eventFilter(QObject* watched, QEvent* event) {
    QLabel* slot = qobject_cast<QLabel*>(watched);
    const int index = slot != nullptr ? hotbarSlots.indexOf(slot) : -1;
    if (index < 0) {
        return false;
    }
    if (event->type() == QEvent::DragEnter) {
        auto* dragEvent = static_cast<QDragEnterEvent*>(event);
        if (dragEvent->mimeData()->hasFormat(QStringLiteral("application/x-tp-chest-slot"))) {
            dragEvent->acceptProposedAction();
        }
        return true;
    }
    if (event->type() == QEvent::Drop) {
        auto* dropEvent = static_cast<QDropEvent*>(event);
        const auto parts = dropEvent->mimeData()
                                   ->data(QStringLiteral("application/x-tp-chest-slot"))
                                   .split(':');
        if (parts.size() == 3) {
            bool okId = false;
            bool okSlot = false;
            bool okCount = false;
            const int chestId = parts[0].toInt(&okId);
            const int chestSlot = parts[1].toInt(&okSlot);
            const int count = parts[2].toInt(&okCount);
            if (okId && okSlot && okCount) {
                emit chestRequested(static_cast<uint16_t>(chestId), static_cast<uint8_t>(index),
                                    static_cast<uint8_t>(chestSlot),
                                    static_cast<uint8_t>(std::min(count, 50)), 1);
            }
        }
        dropEvent->acceptProposedAction();
        return true;
    }
    if (event->type() != QEvent::MouseButtonPress && event->type() != QEvent::MouseMove &&
        event->type() != QEvent::MouseButtonRelease) {
        return false;
    }

    auto* mouse = static_cast<QMouseEvent*>(event);
    if (event->type() == QEvent::MouseButtonPress) {
        dragOrigin_ = mouse->pos();
        if (mouse->button() == Qt::LeftButton) {
            emit selectSlotRequested(static_cast<uint8_t>(index));
        }
        return true;
    }
    if (event->type() == QEvent::MouseButtonRelease) {
        dragOrigin_.reset();
        return true;
    }
    if (!dragOrigin_.has_value() || !(mouse->buttons() & Qt::LeftButton) ||
        (mouse->pos() - *dragOrigin_).manhattanLength() < QApplication::startDragDistance()) {
        return true;
    }
    dragOrigin_.reset();

    // Cualquier ítem no inicial puede arrastrarse: soltar sobre el mapa lo valida como
    // decoración, y soltar sobre el cofre lo deposita. Herramientas y cama quedan afuera.
    const ItemDTO* item = state_.itemInSlot(static_cast<uint8_t>(index));
    if (item == nullptr || item->itemId == static_cast<uint16_t>(ItemId::BED) ||
        toolForItem(item->itemId).has_value()) {
        return true;
    }
    auto* drag = new QDrag(slot);
    auto* mime = new QMimeData();
    mime->setData(QStringLiteral("application/x-tp-slot"), QByteArray::number(index));
    drag->setMimeData(mime);
    drag->setPixmap(hotbarIcon(item->itemId, item->count));
    drag->exec(Qt::CopyAction);
    return true;
}

void InGameScreen::resizeEvent(QResizeEvent* event) {
    BaseScreen::resizeEvent(event);
    if (hotbarPanel != nullptr) {
        hotbarPanel->setGeometry((width() - hotbarPanel->width()) / 2,
                                 height() - hotbarPanel->height() - 8, hotbarPanel->width(),
                                 hotbarPanel->height());
        hotbarPanel->raise();
    }
    if (deathDim != nullptr && deathDim->isVisible()) {
        deathDim->setGeometry(rect());
        deathDim->raise();
    }
    if (!openOverlays_.empty()) {
        QWidget* top = openOverlays_.back();
        top->move(
                mapToGlobal(QPoint((width() - top->width()) / 2, (height() - top->height()) / 2)));
        top->raise();
    }
}

void InGameScreen::setStatus(const QString& text) {
    statusLabel->setText(text);
    statusLabel->setVisible(!text.isEmpty());
}

Direction InGameScreen::currentDirection() const {
    if (std::optional<Direction> direction = activeDirection(pressedKeys)) {
        return *direction;
    }
    const PlayerDTO* player = state_.ownPlayer();
    return player != nullptr ? static_cast<Direction>(player->direction) : Direction::DOWN;
}

void InGameScreen::useSelectedTool(Direction direction) {
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }
    const ItemDTO* item = state_.itemInSlot(player->selectedSlot);
    if (item == nullptr) {
        return;
    }
    if (static_cast<ItemId>(item->itemId) == ItemId::SWORD) {
        emit attackRequested(static_cast<uint8_t>(direction));
        return;
    }
    const auto tool = toolForItem(item->itemId);
    if (tool.has_value()) {
        emit toolRequested(static_cast<uint8_t>(*tool), static_cast<uint8_t>(direction));
    }
}

void InGameScreen::useSelectedToolAt(uint16_t x, uint16_t y) {
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }
    useSelectedTool(ClientState::directionTo(*player, x, y));
}

void InGameScreen::interactAt(uint16_t x, uint16_t y) {
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }
    const Direction direction = ClientState::directionTo(*player, x, y);
    const uint8_t dirByte = static_cast<uint8_t>(direction);

    // Clickear a otro jugador abre el diálogo para elegir cuánto regalar; el servidor
    // después valida distancia, ítem y capacidad del receptor.
    if (const PlayerDTO* other = state_.playerAt(x, y); other != nullptr) {
        const ItemDTO* item = state_.itemInSlot(player->selectedSlot);
        if (item != nullptr) {
            giftCompose->begin(other->id, QString::fromStdString(other->name), player->selectedSlot,
                               item->itemId, item->count);
            openOverlay(giftCompose);
        }
        return;
    }

    // Los animales caminan: se recolecta donde está su sprite, no donde se los colocó.
    if (const EntityDTO* animal = state_.animalAt(x, y); animal != nullptr) {
        const Direction toAnimal = ClientState::directionTo(
                *player, static_cast<uint16_t>(PositionScale::toCells(animal->x)),
                static_cast<uint16_t>(PositionScale::toCells(animal->y)));
        emit collectRequested(static_cast<uint8_t>(toAnimal));
        return;
    }

    if (const EntityDTO* entity = state_.entityAt(x, y); entity != nullptr) {
        switch (static_cast<EntityType>(entity->entityType)) {
            case EntityType::CROP:
                emit harvestRequested(dirByte);
                return;
            case EntityType::ANIMAL:
                emit collectRequested(dirByte);
                return;
            case EntityType::DUNGEON_CHEST:
                if (entity->state == 0) {
                    emit treasureRequested(entity->id);
                }
                return;
            case EntityType::DUNGEON_TRAP:
                return;
            case EntityType::CHEST:
                openChest(entity->id);
                return;
            case EntityType::ENEMY:
            case EntityType::ROCK:
            case EntityType::DECORATION:
            case EntityType::SOIL:
                return;
            case EntityType::PROJECTILE:
                break;
        }
    }

    if (const GroundItemDTO* ground = state_.groundItemAt(x, y); ground != nullptr) {
        // Cualquier ítem del suelo se levanta (leche y huevos, o lo que se tiró con G).
        emit collectRequested(dirByte);
        return;
    }

    if (gameView->bedAt(x, y)) {
        emit sleepRequested(true);
        return;
    }

    if (const auto poi = gameView->npcPoiAt(x, y); poi.has_value()) {
        if (*poi == static_cast<uint8_t>(PointOfInterest::MARKET_ROBIN)) {
            openChestShop();
        } else {
            openMerchantShop(*poi);
        }
        return;
    }

    const ItemDTO* item = state_.itemInSlot(player->selectedSlot);
    if (item == nullptr) {
        return;
    }
    if (const auto crop = cropForSeed(item->itemId); crop.has_value()) {
        emit plantRequested(*crop, dirByte);
    } else if (isDecoration(item->itemId)) {
        emit decorationRequested(player->selectedSlot, x, y);
    }
}

void InGameScreen::onTileHovered(uint16_t x, uint16_t y) { hoveredTile_ = std::make_pair(x, y); }

void InGameScreen::onTileClicked(uint16_t x, uint16_t y, Qt::MouseButton button) {
    if (chestShop->isVisible() || merchantShop->isVisible()) {
        return;
    }
    if (button == Qt::LeftButton) {
        useSelectedToolAt(x, y);
    } else if (button == Qt::RightButton) {
        interactAt(x, y);
    }
}

void InGameScreen::onSlotScrolled(int delta) {
    if (chestShop->isVisible() || merchantShop->isVisible()) {
        return;
    }
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }
    const int next = (static_cast<int>(player->selectedSlot) + delta + 9) % 9;
    emit selectSlotRequested(static_cast<uint8_t>(next));
}

void InGameScreen::hideAllOverlays() {
    for (QWidget* open: openOverlays_) {
        open->hide();
    }
    openOverlays_.clear();
    // Forzar repintado del área que ocupaban: si no, queda la imagen del popup anterior.
    update();
}

void InGameScreen::openOverlay(QWidget* overlay) {
    if (overlay == nullptr) {
        return;
    }
    hideAllOverlays();
    const QPoint local = overlay == chatOverlay ? QPoint(8, height() - overlay->height() - 48) :
                                                  QPoint((width() - overlay->width()) / 2,
                                                         (height() - overlay->height()) / 2);
    overlay->move(mapToGlobal(local));
    overlay->show();
    overlay->raise();
    openOverlays_.push_back(overlay);
    pressedKeys.clear();
    setFocus();
}

void InGameScreen::closeTopOverlay() {
    if (openOverlays_.empty()) {
        return;
    }
    if (sleepOverlay->isVisible()) {
        emit sleepRequested(false);
    }
    hideAllOverlays();
    setFocus();
}

void InGameScreen::openChestShop() {
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }
    chestShop->begin(player->gold);
    openOverlay(chestShop);
    emit npcRequested(static_cast<uint8_t>(PointOfInterest::MARKET_ROBIN));
}

void InGameScreen::openChest(uint16_t chestId) {
    const auto& chests = state_.current().chests;
    const auto chestIt =
            std::find_if(chests.begin(), chests.end(),
                         [chestId](const ChestDTO& chest) { return chest.chestId == chestId; });
    if (chestIt == chests.end()) {
        setStatus("Cofre no disponible");
        return;
    }

    std::vector<ItemDTO> playerItems;
    if (const PlayerDTO* player = state_.ownPlayer(); player != nullptr) {
        playerItems = player->inventory;
    }
    chestOverlay->begin(chestId, chestIt->items, playerItems);
    openOverlay(chestOverlay);
}

void InGameScreen::openMerchantShop(uint8_t poi) {
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }
    QString name;
    if (poi == static_cast<uint8_t>(PointOfInterest::MARKET_PIERRE)) {
        name = "Pierre";
    } else if (poi == static_cast<uint8_t>(PointOfInterest::MARKET_CLINT)) {
        name = "Clint";
    } else if (poi == static_cast<uint8_t>(PointOfInterest::MARKET_MARNIE)) {
        name = "Marnie";
    } else {
        emit npcRequested(poi);
        return;
    }
    merchantShop->begin(name, player->gold);
    openOverlay(merchantShop);
    emit npcRequested(poi);
}

void InGameScreen::showChat(const ChatDTO& chat) {
    chatOverlay->append(chat);
    chestShop->handleChat(chat);
    merchantShop->handleChat(chat);
}

void InGameScreen::showGiftOffer(const GiftOfferDTO& offer) {
    giftDialog->setOffer(offer);
    openOverlay(giftDialog);
}

void InGameScreen::showGiftResult(const GiftResultDTO& result) {
    // El resultado llega después de responder: si algún diálogo de regalo quedó abierto,
    // se cierra acá también para que no bloquee el botón de volver.
    if (giftDialog->isVisible() || giftCompose->isVisible()) {
        closeTopOverlay();
    }
    GiftToast::show(this, result, toastSequence_++);
}

void InGameScreen::showEndDayOk() {
    const PlayerDTO* self = state_.ownPlayer();
    if (self != nullptr && isUnconscious(*self)) {
        return;  // La pantalla de muerte tiene prioridad sobre el fin de día.
    }
    if (self != nullptr && self->sleeping != 0) {
        return;  // Ya confirmó yéndose a dormir: el día avanza solo.
    }
    endDayNeedsConfirmation_ = true;
    endDayOverlay->showDayEnd(static_cast<uint16_t>(state_.current().dayNumber + 1));
    openOverlay(endDayOverlay);
}

void InGameScreen::showDayEnded(uint16_t dayNumber) {
    const PlayerDTO* self = state_.ownPlayer();
    if (self != nullptr && isUnconscious(*self)) {
        return;
    }
    endDayNeedsConfirmation_ = false;
    endDayOverlay->showDayEnd(dayNumber);
    openOverlay(endDayOverlay);
}

void InGameScreen::onEndDayAccepted() {
    const bool confirm = endDayNeedsConfirmation_;
    endDayNeedsConfirmation_ = false;
    closeTopOverlay();
    if (confirm) {
        emit endDayAccepted();
    }
}

void InGameScreen::showNotifications(const std::vector<Notification>& notifications) {
    state_.applyNotifications(notifications);
    if (!isVisible()) {
        return;
    }
    for (const Notification& notification: notifications) {
        QString text;
        switch (notification.type) {
            case NotificationType::WATER_NEEDED:
                text = "Un cultivo necesita agua";
                break;
            case NotificationType::MILK_READY:
                text = "Una vaca está lista para ordeñar";
                break;
            case NotificationType::EGGS_READY:
                text = "Hay huevos listos para recoger";
                break;
        }
        auto* toast = new QLabel(text, this);
        toast->setStyleSheet(
                QString("padding: 6px; color: white; background: rgba(40, 90, 40, 220); "
                        "border: 1px solid #8f8; %1")
                        .arg(UiTheme::fontDeclaration(12)));
        toast->setFixedWidth(240);
        // Las notificaciones de cultivos/animales van arriba a la izquierda; el reloj ya ocupa
        // la esquina derecha y apilarlas ahí tapaba el HUD.
        toast->move(12, 12 + (toastSequence_++ % 5) * 34);
        toast->show();
        QTimer::singleShot(3500, toast, &QObject::deleteLater);
    }
}

void InGameScreen::reset() {
    state_.reset();
    hoveredTile_.reset();
    lastZone_.reset();
    endDayNeedsConfirmation_ = false;
    lastHotbarKey_.clear();
    lastAppearance_.reset();
    victoryAnnounced_ = false;
    for (QWidget* overlay: openOverlays_) {
        overlay->hide();
    }
    openOverlays_.clear();
    if (deathDim != nullptr) {
        deathDim->hide();
    }
    gameView->reset();
    setStatus(QString());
}

void InGameScreen::updateSnapshot(const Snapshot& snapshot) {
    state_.apply(snapshot);

    const Snapshot& current = state_.current();
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }

    if (chestOverlay->isVisible()) {
        const auto& chests = current.chests;
        const auto chestIt = std::find_if(chests.begin(), chests.end(),
                                          [id = chestOverlay->chestId()](const ChestDTO& chest) {
                                              return chest.chestId == id;
                                          });
        static const std::vector<ItemDTO> noItems;
        const std::vector<ItemDTO>& shown = chestIt != chests.end() ? chestIt->items : noItems;
        chestOverlay->refresh(shown, player->inventory);
    }

    if (!lastAppearance_.has_value() || !sameAppearance(*lastAppearance_, player->appearance)) {
        lastAppearance_ = player->appearance;
        menuOverlay->setAppearance(player->appearance);
    }

    const bool sleepVisible = sleepOverlay->isVisible();
    if (player->sleeping != 0 && !current.isDayEnding && !isUnconscious(*player)) {
        if (!sleepVisible) {
            openOverlay(sleepOverlay);
        }
        const auto sleepingCount =
                std::count_if(current.players.begin(), current.players.end(),
                              [](const PlayerDTO& other) { return other.sleeping != 0; });
        sleepOverlay->setCounts(static_cast<int>(sleepingCount),
                                static_cast<int>(current.players.size()));
    } else if (sleepVisible && player->sleeping == 0) {
        hideAllOverlays();
        setFocus();
    }

    const bool unconscious = isUnconscious(*player);
    const bool deathVisible = !openOverlays_.empty() && openOverlays_.back() == deathOverlay;
    if (unconscious) {
        pressedKeys.clear();
        gameView->setLocalMovement(false, false);
        deathDim->setGeometry(rect());
        deathDim->show();
        deathDim->raise();
        if (!deathVisible) {
            openOverlay(deathOverlay);
        }
    } else if (deathVisible) {
        hideAllOverlays();
        deathDim->hide();
        setFocus();
    }

    if (lastZone_.has_value() &&
        (lastZone_->first != player->zone || lastZone_->second != player->dungeonLevel)) {
        // Al cruzar una puerta se suelta el input: con la tecla todavía apretada el jugador
        // reaparecería y volvería a entrar por el marcador de retorno.
        pressedKeys.clear();
        gameView->setLocalMovement(false, false);
        if (chestShop->isVisible() || merchantShop->isVisible()) {
            closeTopOverlay();
        }
    }
    chestShop->setGold(player->gold);
    merchantShop->setGold(player->gold);
    if (communityOverlay->isVisible()) {
        communityOverlay->setBundles(current.communityCenter.bundles);
        communityOverlay->setInventory(player->inventory, player->gold);
    }
    lastZone_ = std::make_pair(player->zone, player->dungeonLevel);

    // La victoria llega en el último snapshot, cuando el servidor ya terminó la partida.
    // Se avisa una sola vez y se corta el procesamiento del resto del snapshot.
    if (current.isGameWon) {
        if (!victoryAnnounced_) {
            victoryAnnounced_ = true;
            emit gameWon();
        }
        return;
    }

    QString hotbarKey = QString::number(player->selectedSlot);
    for (const ItemDTO& item: player->inventory) {
        hotbarKey += QString("|%1/%2/%3").arg(item.itemId).arg(item.count).arg(item.slot);
    }
    if (hotbarKey == lastHotbarKey_) {
        return;
    }
    lastHotbarKey_ = hotbarKey;

    for (int i = 0; i < 9 && i < static_cast<int>(hotbarSlots.size()); ++i) {
        QLabel* slot = hotbarSlots[i];
        if (i == player->selectedSlot) {
            slot->setStyleSheet(QString("background: #ffe0a0; border: 2px solid #FFD700; "
                                        "border-radius: 6px; color: #5a2a12; %1")
                                        .arg(UiTheme::fontDeclaration(13, true)));
        } else {
            slot->setStyleSheet(QString("background: rgba(255, 238, 200, 220); "
                                        "border: 2px solid #8b5a2b; border-radius: 6px; "
                                        "color: #5a2a12; %1")
                                        .arg(UiTheme::fontDeclaration(13, true)));
        }

        const ItemDTO* item = state_.itemInSlot(static_cast<uint8_t>(i));
        if (item == nullptr) {
            slot->setPixmap(QPixmap());
            slot->setText(QString::number(i + 1));
            slot->setToolTip(QString());
        } else {
            const QPixmap icon = hotbarIcon(item->itemId, item->count);
            slot->setPixmap(icon);
            slot->setText(QString());
            slot->setToolTip(QString("Slot %1 — x%2").arg(i + 1).arg(item->count));
        }
    }
}

void InGameScreen::setOwnPlayerId(std::optional<uint16_t> id) { state_.setOwnPlayerId(id); }

void InGameScreen::setAudioVolumes(int soundVolume, int musicVolume) {
    menuOverlay->setAudioVolumes(soundVolume, musicVolume);
}

void InGameScreen::setGameInfo(const QString& inviteCode, bool multiplayer, bool owner) {
    menuOverlay->setGameInfo(inviteCode, multiplayer, owner);
    deathOverlay->setMultiplayer(multiplayer);
}

void InGameScreen::onEnter() {
    gameView->start();
    moveTimer->start();
    setFocus();
    pressedKeys.clear();
    lastZone_.reset();
}

void InGameScreen::onExit() {
    gameView->stop();
    moveTimer->stop();
    pressedKeys.clear();
    lastZone_.reset();
}

void InGameScreen::keyPressEvent(QKeyEvent* event) {
    if (deathDim != nullptr && deathDim->isVisible()) {
        return;  // inconsciente: solo el popup de reaparecer acepta entrada
    }
    if (event->key() == Qt::Key_Escape && !openOverlays_.empty()) {
        closeTopOverlay();
        return;
    }
    if (chestShop->isVisible() || merchantShop->isVisible()) {
        return;
    }
    if (event->isAutoRepeat()) {
        if (openOverlays_.empty()) {
            if (!pressedKeys.contains(event->key())) {
                pressedKeys.append(event->key());
            }
        }
        BaseScreen::keyPressEvent(event);
        return;
    }

    switch (event->key()) {
        case Qt::Key_Escape:
        case Qt::Key_E:
            openOverlay(menuOverlay);
            return;
        case Qt::Key_M:
            mapOverlay->setData(gameView->world(), state_.current());
            openOverlay(mapOverlay);
            return;
        case Qt::Key_F: {
            const PlayerDTO* player = state_.ownPlayer();
            communityOverlay->setBundles(state_.current().communityCenter.bundles);
            if (player != nullptr) {
                communityOverlay->setInventory(player->inventory, player->gold);
            }
            openOverlay(communityOverlay);
            return;
        }
        case Qt::Key_F1:
            openOverlay(cheatPanel);
            return;
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_T:
            openOverlay(chatOverlay);
            chatOverlay->focusInput();
            return;
        default:
            break;
    }

    if (!openOverlays_.empty()) {
        return;
    }
    if (!pressedKeys.contains(event->key())) {
        pressedKeys.append(event->key());
    }

    if (event->key() >= Qt::Key_1 && event->key() <= Qt::Key_9) {
        emit selectSlotRequested(static_cast<uint8_t>(event->key() - Qt::Key_1));
    } else if (event->key() == Qt::Key_G) {
        // G tira al suelo lo que tenés en la mano (todo el montón; con Shift, de a una unidad).
        const PlayerDTO* player = state_.ownPlayer();
        const ItemDTO* item = player != nullptr ? state_.itemInSlot(player->selectedSlot) : nullptr;
        if (item != nullptr) {
            const bool one = (event->modifiers() & Qt::ShiftModifier) != 0;
            emit dropRequested(player->selectedSlot, one ? 1 : item->count);
        }
    } else if (event->key() == Qt::Key_C) {
        useSelectedTool(currentDirection());
    } else if (event->key() == Qt::Key_X && hoveredTile_.has_value()) {
        interactAt(hoveredTile_->first, hoveredTile_->second);
    }

    BaseScreen::keyPressEvent(event);
}

void InGameScreen::keyReleaseEvent(QKeyEvent* event) {
    pressedKeys.removeAll(event->key());
    BaseScreen::keyReleaseEvent(event);
}

void InGameScreen::sendMovement() {
    if (deathDim != nullptr && deathDim->isVisible()) {
        gameView->setLocalMovement(false, false);
        return;
    }
    const bool running = pressedKeys.contains(Qt::Key_Shift);
    const std::optional<Direction> direction = activeDirection(pressedKeys);
    gameView->setLocalMovement(direction.has_value(), running);
    if (direction.has_value()) {
        emit moveRequested(static_cast<uint8_t>(*direction), running);
    }
}
