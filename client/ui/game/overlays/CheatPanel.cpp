#include "CheatPanel.h"

#include <QMenu>

#include "common/constants/model/BundleId.h"
#include "common/constants/model/CheatCode.h"
#include "ui/widgets/UiTheme.h"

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

    auto* bundleButton = new QPushButton("Completar bundle ▾", this);
    UiTheme::applyButton(bundleButton);
    grid->addWidget(bundleButton, row / 2, row % 2);
    auto* bundleMenu = new QMenu(bundleButton);
    const char* const bundleNames[] = {"Cultivos", "Metales", "Productos animales", "Pelea",
                                       "Dinero"};
    for (uint8_t id = 0; id < BUNDLE_COUNT; ++id) {
        const QAction* action = bundleMenu->addAction(bundleNames[id]);
        connect(action, &QAction::triggered, this, [this, id]() {
            emit cheatRequested(static_cast<uint8_t>(CheatCode::COMPLETE_BUNDLE), id, 0);
        });
    }
    bundleButton->setMenu(bundleMenu);
    resize(560, 400);
}
