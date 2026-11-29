#include "InGameScreen.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <utility>
#include <vector>

#include "common/constants/model/Direction.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/NotificationType.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/constants/model/RotatableItem.h"
#include "common/snapshots/PositionScale.h"
#include "game/InteractionResolver.h"
#include "game/ItemRules.h"
#include "game/PlayerRules.h"
#include "ui/controllers/OverlayController.h"
#include "ui/game/HotbarWidget.h"
#include "ui/widgets/UiTheme.h"

namespace {

bool sameAppearance(const CharacterAppearance& a, const CharacterAppearance& b) {
    return a.skinIndex == b.skinIndex && a.hairIndex == b.hairIndex &&
           a.hairColorIndex == b.hairColorIndex && a.shirtIndex == b.shirtIndex &&
           a.pantsIndex == b.pantsIndex && a.hatIndex == b.hatIndex &&
           a.accessoryIndex == b.accessoryIndex;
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

    UiTheme::applyHudLabel(dayLabel);
    UiTheme::applyHudLabel(goldLabel);
    UiTheme::applyHudLabel(energyLabel);
    UiTheme::applyHudLabel(healthLabel);
    UiTheme::applyHudLabel(slotLabel);
    UiTheme::applyHudLabel(nameLabel);
    UiTheme::applyDangerLabel(leaveButton, true);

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
    UiTheme::applyDangerLabel(statusLabel);
    statusLabel->setWordWrap(true);
    statusLabel->hide();
    mainLayout->addWidget(statusLabel);
    mainLayout->addWidget(gameView, 1);

    // Hotbar (9 slots): se ubica en resizeEvent para que el GameView con stretch no la tape.
    hotbar = new HotbarWidget(state_, this);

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
    connect(hotbar, &HotbarWidget::slotSelected, this,
            [this](uint8_t slot) { emit inventoryCommand(SelectSlotCmd{slot}); });
    connect(hotbar, &HotbarWidget::chestDropRequested, this,
            [this](uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot, uint8_t quantity) {
                emit worldCommand(ChestTransferCmd{chestId, playerSlot, chestSlot, quantity, 1});
            });
    connect(gameView, &GameView::dragStarted, this, [this]() {
        pressedKeys.clear();
        gameView->setLocalMovement(false, false);
    });
    connect(hotbar, &HotbarWidget::objectPickupRequested, this,
            [this](uint16_t objectId, uint8_t objectType) {
                emit worldCommand(PickupObjectCmd{objectId, objectType});
            });
    connect(gameView, &GameView::decorationMoveRequested, this,
            [this](uint16_t objectId, uint8_t objectType, uint16_t x, uint16_t y) {
                emit worldCommand(MoveDecorationCmd{objectId, objectType, x, y});
            });
    connect(gameView, &GameView::itemDropped, this, [this](uint8_t slot, uint16_t x, uint16_t y) {
        const ItemDTO* item = state_.itemInSlot(slot);
        if (item != nullptr && ItemRules::isDecoration(item->itemId)) {
            emit worldCommand(PlaceDecorationCmd{slot, x, y});
        }
    });

    overlays = new OverlayController(this, state_, this);
    connect(overlays->sleep(), &SleepOverlay::wakeRequested, this, &InGameScreen::closeTopOverlay);

    // Velo que tapa el mapa mientras el jugador está inconsciente. El popup de DeathOverlay es
    // una ventana separada, así que queda por encima de este widget.
    deathDim = new QWidget(this);
    deathDim->setAttribute(Qt::WA_StyledBackground, true);
    deathDim->setStyleSheet(UiTheme::dimStyle());
    deathDim->hide();

    connect(overlays->chat(), &ChatOverlay::messageSubmitted, this,
            [this](const QString& text) { emit socialCommand(ChatCmd{text}); });
    connect(overlays->chest(), &ChestOverlay::transferRequested, this,
            [this](uint16_t chestId, uint8_t playerSlot, uint8_t chestSlot, uint8_t quantity,
                   uint8_t action) {
                emit worldCommand(
                        ChestTransferCmd{chestId, playerSlot, chestSlot, quantity, action});
            });
    connect(overlays->chest(), &ChestOverlay::closeRequested, this, &InGameScreen::closeTopOverlay);
    connect(overlays->merchantShop(), &MerchantShopOverlay::commandRequested, this,
            [this](const QString& text) { emit socialCommand(ChatCmd{text}); });
    connect(overlays->merchantShop(), &MerchantShopOverlay::closeRequested, this,
            &InGameScreen::closeTopOverlay);
    connect(overlays->menu(), &MenuOverlay::convertRequested, this,
            [this](uint8_t maxPlayers) { emit socialCommand(ConvertCmd{maxPlayers}); });
    connect(overlays->menu(), &MenuOverlay::exitRequested, this, &InGameScreen::exitRequested);
    connect(overlays->menu(), &MenuOverlay::volumesChanged, this,
            [this](int sound, int music) { emit socialCommand(VolumesCmd{sound, music}); });
    connect(overlays->menu(), &MenuOverlay::fullscreenToggled, this,
            &InGameScreen::fullscreenToggled);
    connect(overlays->community(), &CommunityOverlay::donateRequested, this,
            [this](uint8_t bundle, uint8_t slot, uint8_t quantity) {
                emit socialCommand(DonateCmd{bundle, slot, quantity});
            });
    connect(overlays->community(), &CommunityOverlay::moneyRequested, this,
            [this](uint32_t amount) { emit socialCommand(MoneyCmd{amount}); });
    connect(overlays->giftCompose(), &GiftComposeDialog::confirmed, this,
            [this](uint16_t recipientId, uint8_t slot, uint8_t quantity) {
                closeTopOverlay();
                emit socialCommand(GiftCmd{recipientId, slot, quantity});
            });
    connect(overlays->giftCompose(), &GiftComposeDialog::cancelled, this,
            [this]() { closeTopOverlay(); });
    connect(overlays->giftDialog(), &GiftDialog::answered, this,
            [this](uint32_t giftId, bool accept) {
                closeTopOverlay();
                emit socialCommand(GiftAnswerCmd{giftId, accept});
            });
    connect(overlays->endDay(), &EndDayOverlay::accepted, this, &InGameScreen::onEndDayAccepted);
    connect(overlays->death(), &DeathOverlay::respawnRequested, this,
            [this]() { emit worldCommand(RespawnCmd{}); });
    connect(overlays->cheatPanel(), &CheatPanel::cheatRequested, this,
            [this](uint8_t code, uint8_t bundle, int32_t amount) {
                emit socialCommand(CheatCmd{code, bundle, amount});
            });
}

void InGameScreen::resizeEvent(QResizeEvent* event) {
    BaseScreen::resizeEvent(event);
    hotbar->reposition();
    if (deathDim != nullptr && deathDim->isVisible()) {
        deathDim->setGeometry(rect());
        deathDim->raise();
    }
    overlays->repositionTop();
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
        emit worldCommand(AttackCmd{static_cast<uint8_t>(direction)});
        return;
    }
    const auto tool = ItemRules::toolForItem(item->itemId);
    if (tool.has_value()) {
        emit worldCommand(ToolCmd{static_cast<uint8_t>(*tool), static_cast<uint8_t>(direction)});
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

    InteractionScene scene;
    scene.x = x;
    scene.y = y;
    scene.direction = static_cast<uint8_t>(ClientState::directionTo(*player, x, y));
    scene.groundItem = state_.groundItemAt(x, y) != nullptr;

    // El regalo necesita el destino; el resolver solo decide que la acción es un regalo.
    const PlayerDTO* giftTarget = nullptr;
    if (const PlayerDTO* other = state_.playerAt(x, y); other != nullptr) {
        scene.otherPlayer = true;
        giftTarget = other;
    }

    // Los animales caminan: se recolecta donde está su sprite, no donde se los colocó.
    if (const EntityDTO* animal = state_.animalAt(x, y); animal != nullptr) {
        scene.animal = true;
        scene.animalDirection = static_cast<uint8_t>(ClientState::directionTo(
                *player, static_cast<uint16_t>(PositionScale::toCells(animal->x)),
                static_cast<uint16_t>(PositionScale::toCells(animal->y))));
    }

    if (const EntityDTO* entity = state_.entityAt(x, y); entity != nullptr) {
        scene.entityType = entity->entityType;
        scene.entityClosed = entity->state == 0;
        scene.entityId = entity->id;
    }

    scene.bed = gameView->bedAt(x, y);
    scene.poi = gameView->npcPoiAt(x, y);

    const ItemDTO* item = state_.itemInSlot(player->selectedSlot);
    scene.selectedSlot = player->selectedSlot;
    scene.hasSelectedItem = item != nullptr;
    if (item != nullptr) {
        scene.crop = ItemRules::cropForSeed(item->itemId);
        scene.decoration = ItemRules::isDecoration(item->itemId);
    }

    const Interaction action = InteractionResolver::resolve(scene);
    switch (action.kind) {
        case Interaction::Kind::None:
            return;
        case Interaction::Kind::Collect:
            emit worldCommand(CollectCmd{action.direction});
            return;
        case Interaction::Kind::Gift: {
            // El servidor valida distancia, ítem y capacidad del receptor.
            const ItemDTO* gift = state_.itemInSlot(action.slot);
            overlays->giftCompose()->begin(giftTarget->id, QString::fromStdString(giftTarget->name),
                                           action.slot, gift->itemId, gift->count);
            openOverlay(overlays->giftCompose());
            return;
        }
        case Interaction::Kind::Harvest:
            emit worldCommand(HarvestCmd{action.direction});
            return;
        case Interaction::Kind::Treasure:
            emit worldCommand(TreasureCmd{action.entityId});
            return;
        case Interaction::Kind::OpenChest:
            openChest(action.entityId);
            return;
        case Interaction::Kind::Sleep:
            emit worldCommand(SleepCmd{true});
            return;
        case Interaction::Kind::OpenMerchantShop:
            openMerchantShop(action.poi);
            return;
        case Interaction::Kind::Plant:
            emit worldCommand(PlantCmd{action.crop, action.direction});
            return;
        case Interaction::Kind::PlaceDecoration:
            emit worldCommand(PlaceDecorationCmd{action.slot, action.x, action.y});
            return;
    }
}

void InGameScreen::onTileHovered(uint16_t x, uint16_t y) { hoveredTile_ = std::make_pair(x, y); }

void InGameScreen::onTileClicked(uint16_t x, uint16_t y, Qt::MouseButton button) {
    if (overlays->merchantShop()->isVisible()) {
        return;
    }
    if (button == Qt::LeftButton) {
        // Un click sobre el cofre abre/interactúa con él, nunca ataca con el arma equipada.
        const EntityDTO* placed = gameView->decorationAt(x, y);
        if (placed != nullptr && placed->entityType == static_cast<uint8_t>(EntityType::CHEST)) {
            return;
        }
        useSelectedToolAt(x, y);
    } else if (button == Qt::RightButton) {
        interactAt(x, y);
    }
}

void InGameScreen::onSlotScrolled(int delta) {
    if (overlays->merchantShop()->isVisible()) {
        return;
    }
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }
    const int next = (static_cast<int>(player->selectedSlot) + delta + 9) % 9;
    emit inventoryCommand(SelectSlotCmd{static_cast<uint8_t>(next)});
}

void InGameScreen::hideAllOverlays() { overlays->hideAll(); }

void InGameScreen::openOverlay(QWidget* overlay) {
    if (overlay == nullptr) {
        return;
    }
    overlays->open(overlay);
    pressedKeys.clear();
    setFocus();
}

void InGameScreen::closeTopOverlay() {
    if (!overlays->hasOpen()) {
        return;
    }
    if (overlays->sleep()->isVisible()) {
        emit worldCommand(SleepCmd{false});
    }
    overlays->closeTop();
    setFocus();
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
    overlays->chest()->begin(chestId, chestIt->items, playerItems);
    openOverlay(overlays->chest());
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
    } else if (poi == static_cast<uint8_t>(PointOfInterest::MARKET_ROBIN)) {
        name = "Robin";
    } else {
        emit worldCommand(NpcCmd{poi});
        return;
    }
    overlays->merchantShop()->begin(name, player->gold);
    openOverlay(overlays->merchantShop());
    emit worldCommand(NpcCmd{poi});
}

void InGameScreen::showChat(const ChatDTO& chat) { overlays->presentChat(chat); }

void InGameScreen::showGiftOffer(const GiftOfferDTO& offer) {
    overlays->presentGiftOffer(offer);
    openOverlay(overlays->giftDialog());
}

void InGameScreen::showGiftResult(const GiftResultDTO& result) {
    // El resultado llega después de responder: si algún diálogo de regalo quedó abierto,
    // se cierra acá también para que no bloquee el botón de volver.
    if (overlays->giftDialog()->isVisible() || overlays->giftCompose()->isVisible()) {
        closeTopOverlay();
    }
    overlays->presentGiftResult(result);
}

void InGameScreen::showEndDayOk() {
    const PlayerDTO* self = state_.ownPlayer();
    if (self != nullptr && PlayerRules::isUnconscious(*self)) {
        return;  // La pantalla de muerte tiene prioridad sobre el fin de día.
    }
    if (self != nullptr && self->sleeping != 0) {
        return;  // Ya confirmó yéndose a dormir: el día avanza solo.
    }
    endDayNeedsConfirmation_ = true;
    overlays->showEndDay(static_cast<uint16_t>(state_.current().dayNumber + 1));
    openOverlay(overlays->endDay());
}

void InGameScreen::showDayEnded(uint16_t dayNumber) {
    const PlayerDTO* self = state_.ownPlayer();
    if (self != nullptr && PlayerRules::isUnconscious(*self)) {
        return;
    }
    endDayNeedsConfirmation_ = false;
    overlays->showEndDay(dayNumber);
    openOverlay(overlays->endDay());
}

void InGameScreen::onEndDayAccepted() {
    const bool confirm = endDayNeedsConfirmation_;
    endDayNeedsConfirmation_ = false;
    closeTopOverlay();
    if (confirm) {
        emit socialCommand(EndDayCmd{});
    }
}

void InGameScreen::showNotifications(const std::vector<Notification>& notifications) {
    std::vector<Notification> toasts;
    for (const Notification& notification: notifications) {
        if (notification.type == NotificationType::BLOOD) {
            gameView->addBlood(notification.position.x, notification.position.y,
                               static_cast<uint8_t>(notification.zone), notification.dungeonLevel);
        } else {
            toasts.push_back(notification);
        }
    }
    overlays->showNotifications(toasts);
}

void InGameScreen::reset() {
    state_.reset();
    hoveredTile_.reset();
    lastZone_.reset();
    endDayNeedsConfirmation_ = false;
    hotbar->reset();
    lastAppearance_.reset();
    victoryAnnounced_ = false;
    cheatsEnabled_ = true;
    overlays->hideAll();
    if (deathDim != nullptr) {
        deathDim->hide();
    }
    gameView->reset();
    setStatus(QString());
}

void InGameScreen::updateSnapshot(const Snapshot& snapshot) {
    state_.apply(snapshot);
    cheatsEnabled_ = snapshot.cheatsEnabled;

    const Snapshot& current = state_.current();
    const PlayerDTO* player = state_.ownPlayer();
    if (player == nullptr) {
        return;
    }

    if (overlays->chest()->isVisible()) {
        const auto& chests = current.chests;
        const auto chestIt =
                std::find_if(chests.begin(), chests.end(),
                             [id = overlays->chest()->chestId()](const ChestDTO& chest) {
                                 return chest.chestId == id;
                             });
        static const std::vector<ItemDTO> noItems;
        const std::vector<ItemDTO>& shown = chestIt != chests.end() ? chestIt->items : noItems;
        overlays->chest()->refresh(shown, player->inventory);
    }

    if (!lastAppearance_.has_value() || !sameAppearance(*lastAppearance_, player->appearance)) {
        lastAppearance_ = player->appearance;
        overlays->menu()->setAppearance(player->appearance);
    }

    const bool sleepVisible = overlays->sleep()->isVisible();
    if (player->sleeping != 0 && !current.isDayEnding && !PlayerRules::isUnconscious(*player)) {
        if (!sleepVisible) {
            openOverlay(overlays->sleep());
        }
        const auto sleepingCount =
                std::count_if(current.players.begin(), current.players.end(),
                              [](const PlayerDTO& other) { return other.sleeping != 0; });
        overlays->sleep()->setCounts(static_cast<int>(sleepingCount),
                                     static_cast<int>(current.players.size()));
    } else if (sleepVisible && player->sleeping == 0) {
        hideAllOverlays();
        setFocus();
    }

    const bool unconscious = PlayerRules::isUnconscious(*player);
    const bool deathVisible = overlays->isTop(overlays->death());
    if (unconscious) {
        pressedKeys.clear();
        gameView->setLocalMovement(false, false);
        deathDim->setGeometry(rect());
        deathDim->show();
        deathDim->raise();
        if (!deathVisible) {
            openOverlay(overlays->death());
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
        if (overlays->merchantShop()->isVisible()) {
            closeTopOverlay();
        }
    }
    overlays->merchantShop()->setGold(player->gold);
    if (overlays->community()->isVisible()) {
        overlays->community()->setBundles(current.communityCenter.bundles);
        overlays->community()->setInventory(player->inventory, player->gold);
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

    hotbar->render(player->selectedSlot);
}

void InGameScreen::setOwnPlayerId(std::optional<uint16_t> id) { state_.setOwnPlayerId(id); }

void InGameScreen::setAudioVolumes(int soundVolume, int musicVolume) {
    overlays->menu()->setAudioVolumes(soundVolume, musicVolume);
}

void InGameScreen::setGameInfo(const QString& inviteCode, bool multiplayer, bool owner) {
    overlays->menu()->setGameInfo(inviteCode, multiplayer, owner);
    overlays->death()->setMultiplayer(multiplayer);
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
    if (event->key() == Qt::Key_Escape && overlays->hasOpen()) {
        closeTopOverlay();
        return;
    }
    if (overlays->merchantShop()->isVisible()) {
        return;
    }
    if (event->isAutoRepeat()) {
        if (!overlays->hasOpen()) {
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
            openOverlay(overlays->menu());
            return;
        case Qt::Key_M:
            overlays->map()->setData(gameView->world(), state_.current());
            openOverlay(overlays->map());
            return;
        case Qt::Key_F: {
            const PlayerDTO* player = state_.ownPlayer();
            overlays->community()->setBundles(state_.current().communityCenter.bundles);
            if (player != nullptr) {
                overlays->community()->setInventory(player->inventory, player->gold);
            }
            openOverlay(overlays->community());
            return;
        }
        case Qt::Key_F1:
            if (cheatsEnabled_) {
                openOverlay(overlays->cheatPanel());
            }
            return;
        case Qt::Key_Return:
        case Qt::Key_Enter:
        case Qt::Key_T:
            openOverlay(overlays->chat());
            overlays->chat()->focusInput();
            return;
        default:
            break;
    }

    if (overlays->hasOpen()) {
        return;
    }
    if (!pressedKeys.contains(event->key())) {
        pressedKeys.append(event->key());
    }

    if (event->key() >= Qt::Key_1 && event->key() <= Qt::Key_9) {
        emit inventoryCommand(SelectSlotCmd{static_cast<uint8_t>(event->key() - Qt::Key_1)});
    } else if (event->key() == Qt::Key_G) {
        // G tira al suelo lo que tenés en la mano (todo el montón; con Shift, de a una unidad).
        const PlayerDTO* player = state_.ownPlayer();
        const ItemDTO* item = player != nullptr ? state_.itemInSlot(player->selectedSlot) : nullptr;
        if (item != nullptr) {
            const bool one = (event->modifiers() & Qt::ShiftModifier) != 0;
            emit inventoryCommand(
                    DropCmd{player->selectedSlot, static_cast<uint8_t>(one ? 1 : item->count)});
        }
    } else if (event->key() == Qt::Key_C) {
        useSelectedTool(currentDirection());
    } else if (event->key() == Qt::Key_R && hoveredTile_.has_value()) {
        // Gira el mueble que está bajo el cursor, si se ve distinto al girarlo.
        const EntityDTO* placed = gameView->decorationAt(hoveredTile_->first, hoveredTile_->second);
        if (placed != nullptr &&
            placed->entityType == static_cast<uint8_t>(EntityType::DECORATION) &&
            isRotatableDecoration(placed->subType)) {
            emit worldCommand(RotateObjectCmd{placed->id});
        }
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
        emit worldCommand(MoveCmd{static_cast<uint8_t>(*direction), running});
    }
}
