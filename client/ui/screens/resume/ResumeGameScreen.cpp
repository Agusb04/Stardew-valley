#include "ResumeGameScreen.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>
#include <vector>

#include "common/constants/ui/UIConstants.h"
#include "ui/screens/buttons/SpriteButton.h"
#include "ui/utils/SpriteUtils.h"

ResumeGameScreen::ResumeGameScreen(QWidget* parent): BaseScreen(parent) {
    setBackgroundImage(UIPaths::SETTINGS_BG);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(60, 40, 60, 40);
    layout->setSpacing(16);
    layout->addStretch(1);

    auto* header = new QHBoxLayout();
    header->setSpacing(14);
    layout->addLayout(header);

    gamesList = new QListWidget(this);
    gamesList->setMinimumSize(520, 260);
    gamesList->setStyleSheet(
            QStringLiteral("QListWidget { border-image: url(%1) 22 22 22 22 stretch stretch; "
                           "padding: 26px; color: #7a1f00; font: bold 15px 'Sans'; } "
                           "QListWidget::item { padding: 6px; border-bottom: 1px solid "
                           "rgba(120, 60, 10, 60); } "
                           "QListWidget::item:selected { background: rgba(255, 180, 60, 140); "
                           "color: #5a1000; }")
                    .arg(UIPaths::MENU_PANEL));
    layout->addWidget(gamesList, 0, Qt::AlignCenter);

    const QPixmap buttonsSheet = SpriteUtils::loadTransparentPixmap(UIPaths::LOBBY_BUTTONS);
    const SpriteUtils::ButtonStateRects loadRects = SpriteUtils::getGrid3x5Rects(buttonsSheet, 1);
    auto* loadButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, loadRects.normal, loadRects.hover,
                                        loadRects.pressed, loadRects.disabled, this);
    loadButton->setFixedSize(290, 58);
    layout->addWidget(loadButton, 0, Qt::AlignCenter);
    layout->addStretch(1);

    addBackButtonToLayout(layout, ScreenType::MainMenu);

    connect(loadButton, &QPushButton::clicked, this, &ResumeGameScreen::loadSelected);
    connect(gamesList, &QListWidget::itemDoubleClicked, this, [this]() { loadSelected(); });
}

void ResumeGameScreen::onEnter() { emit refreshRequested(); }

void ResumeGameScreen::setGames(const std::vector<SavedGameInfo>& games) {
    games_ = games;
    gamesList->clear();
    for (const SavedGameInfo& game: games) {
        const QString mode = game.isMultiplayer ? QStringLiteral("Multijugador") :
                                                  QStringLiteral("Singleplayer");
        gamesList->addItem(QStringLiteral("%1 — %2 (%3, día %4)")
                                   .arg(QString::fromStdString(game.gameName))
                                   .arg(QString::fromStdString(game.playerName))
                                   .arg(mode)
                                   .arg(game.day));
    }
}

void ResumeGameScreen::loadSelected() {
    const int row = gamesList->currentRow();
    if (row < 0 || row >= static_cast<int>(games_.size())) {
        return;
    }
    const SavedGameInfo& game = games_[static_cast<std::size_t>(row)];
    emit resumeRequested(QString::fromStdString(game.inviteCode),
                         QString::fromStdString(game.playerName), game.isMultiplayer);
}
