#include "ResumeGameScreen.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>
#include <vector>

#include "common/constants/ui/UIConstants.h"

ResumeGameScreen::ResumeGameScreen(QWidget* parent): BaseScreen(parent) {
    setBackgroundImage(UIPaths::MAIL_BACKGROUND);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(40, 40, 40, 40);
    layout->addStretch();

    auto* content = new QHBoxLayout();
    auto* icon = new QLabel(this);
    icon->setPixmap(QPixmap(UIPaths::SAVED_GAMES_ICON)
                            .scaled(120, 220, Qt::KeepAspectRatio, Qt::FastTransformation));
    gamesList = new QListWidget(this);
    gamesList->setMinimumWidth(420);
    content->addWidget(icon, 0, Qt::AlignCenter);
    content->addWidget(gamesList);
    layout->addLayout(content);

    auto* loadButton = new QPushButton("Cargar partida", this);
    layout->addWidget(loadButton, 0, Qt::AlignCenter);
    layout->addStretch();
    addBackButtonToLayout(layout, ScreenType::MainMenu);

    connect(loadButton, &QPushButton::clicked, this, &ResumeGameScreen::loadSelected);
    connect(gamesList, &QListWidget::itemDoubleClicked, this, [this]() { loadSelected(); });
}

void ResumeGameScreen::onEnter() { emit refreshRequested(); }

void ResumeGameScreen::setGames(const std::vector<SavedGameInfo>& games) {
    games_ = games;
    gamesList->clear();
    for (const SavedGameInfo& game: games) {
        QString mode = game.isMultiplayer ? "Multijugador" : "Singleplayer";
        gamesList->addItem(QString("%1 — %2 (%3, día %4) [%5]")
                                   .arg(QString::fromStdString(game.gameName))
                                   .arg(QString::fromStdString(game.playerName))
                                   .arg(mode)
                                   .arg(game.day)
                                   .arg(QString::fromStdString(game.inviteCode)));
    }
}

void ResumeGameScreen::loadSelected() {
    const int row = gamesList->currentRow();
    if (row < 0 || row >= static_cast<int>(games_.size())) {
        return;
    }
    const SavedGameInfo& game = games_[static_cast<std::size_t>(row)];
    emit resumeRequested(QString::fromStdString(game.inviteCode),
                         QString::fromStdString(game.playerName));
}
