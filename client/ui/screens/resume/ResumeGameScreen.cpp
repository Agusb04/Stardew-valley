#include "ResumeGameScreen.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>
#include <optional>
#include <vector>

#include "common/constants/ui/UIConstants.h"
#include "ui/game/overlays/GamePopup.h"
#include "ui/widgets/LobbyPopup.h"
#include "ui/widgets/SpriteButton.h"
#include "ui/widgets/SpriteUtils.h"
#include "ui/widgets/UiTheme.h"
#include "ui/widgets/WoodPanel.h"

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
    // Tamaño mínimo moderado: el QScrollArea de MainWindow se encarga de ventanas muy chicas,
    // pero no queremos que en un 1080p aparezca una barra de scroll vertical sin necesidad.
    gamesList->setMinimumSize(940, 440);
    gamesList->setStyleSheet(
            QStringLiteral("QListWidget { background: transparent; border: none; "
                           "color: %1; %2 } "
                           "QListWidget::item { padding: 10px; border-bottom: 1px solid "
                           "rgba(120, 60, 10, 60); } "
                           "QListWidget::item:selected { background: rgba(255, 180, 60, 140); "
                           "color: %3; }")
                    .arg(UiTheme::INK, UiTheme::fontDeclaration(16, true), UiTheme::TITLE));

    previewLabel = new QLabel(this);
    previewLabel->setAlignment(Qt::AlignCenter);
    previewLabel->setFixedSize(212, 212);
    previewLabel->setStyleSheet("background: rgba(255, 238, 200, 190); border: 2px solid #8b5a2b; "
                                "border-radius: 8px;");

    auto* listRow = new QHBoxLayout();
    listRow->setSpacing(18);
    listRow->addWidget(gamesList, 1);
    auto* previewColumn = new QVBoxLayout();
    previewColumn->setSpacing(8);
    auto* previewTitle = new QLabel("Tu personaje", this);
    previewTitle->setAlignment(Qt::AlignCenter);
    UiTheme::applyLabel(previewTitle, 16, true);
    previewColumn->addWidget(previewTitle);
    previewColumn->addWidget(previewLabel, 0, Qt::AlignCenter);
    previewColumn->addStretch();
    listRow->addLayout(previewColumn);

    auto* panel = new WoodPanel(this);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(100, 100, 100, 100);
    panelLayout->addLayout(listRow);
    layout->addWidget(panel, 1, Qt::AlignCenter);

    const QPixmap buttonsSheet = SpriteUtils::loadTransparentPixmap(UIPaths::LOBBY_BUTTONS);
    const SpriteUtils::ButtonStateRects loadRects = SpriteUtils::getLobbyButtonRects(1);
    loadButton = new SpriteButton(UIPaths::LOBBY_BUTTONS, loadRects.normal, loadRects.hover,
                                  loadRects.pressed, loadRects.disabled, this);
    loadButton->setFixedSize(220, 152);
    loadButton->setToolTip("Retomar partida");
    layout->addWidget(loadButton, 0, Qt::AlignCenter);

    summaryButton = new QPushButton("Ver resumen", this);
    summaryButton->setFixedSize(290, 40);
    UiTheme::applyButton(summaryButton, 14);
    layout->addWidget(summaryButton, 0, Qt::AlignCenter);
    addBackButtonToLayout(layout, ScreenType::MainMenu);
    layout->addStretch(1);

    connect(loadButton, &QPushButton::clicked, this, &ResumeGameScreen::loadSelected);
    connect(summaryButton, &QPushButton::clicked, this, &ResumeGameScreen::showSummary);
    connect(gamesList, &QListWidget::itemSelectionChanged, this,
            &ResumeGameScreen::onSelectionChanged);
    connect(gamesList, &QListWidget::itemDoubleClicked, this, [this]() {
        const QListWidgetItem* item = gamesList->currentItem();
        if (item != nullptr && item->data(Qt::UserRole).toBool()) {
            showSummary();
        } else {
            loadSelected();
        }
    });
    onSelectionChanged();
}

void ResumeGameScreen::onEnter() { emit refreshRequested(); }

void ResumeGameScreen::setGames(const std::vector<SavedGameInfo>& games) {
    gamesList->clear();
    games_ = games;
    for (const SavedGameInfo& game: games) {
        const QString mode = game.isMultiplayer ? QStringLiteral("Multijugador") :
                                                  QStringLiteral("Singleplayer");
        QListWidgetItem* item = new QListWidgetItem(
                QStringLiteral("%1 — %2 (%3, día %4)%5")
                        .arg(QString::fromStdString(game.gameName))
                        .arg(QString::fromStdString(game.playerName))
                        .arg(mode)
                        .arg(game.day)
                        .arg(game.completed ? QStringLiteral(" · Completada") : QString()));
        item->setData(Qt::UserRole, game.completed);
        gamesList->addItem(item);
    }
    if (!games_.empty()) {
        gamesList->setCurrentRow(0);
    }
    onSelectionChanged();
}

std::optional<CharacterAppearance> ResumeGameScreen::selectedAppearance() const {
    const int row = gamesList->currentRow();
    if (row < 0 || row >= static_cast<int>(games_.size())) {
        return std::nullopt;
    }
    return games_[static_cast<std::size_t>(row)].appearance;
}

void ResumeGameScreen::onSelectionChanged() {
    const QListWidgetItem* item = gamesList->currentItem();
    loadButton->setEnabled(item != nullptr && !item->data(Qt::UserRole).toBool());
    summaryButton->setEnabled(item != nullptr);
    updatePreview();
}

void ResumeGameScreen::updatePreview() {
    if (previewLabel == nullptr) {
        return;
    }
    const int row = gamesList->currentRow();
    if (row < 0 || row >= static_cast<int>(games_.size())) {
        previewLabel->clear();
        return;
    }
    const SavedGameInfo& game = games_[static_cast<std::size_t>(row)];
    previewLabel->setPixmap(GamePopup::characterPixmap(game.appearance, 196));
}

void ResumeGameScreen::showSummary() {
    const int row = gamesList->currentRow();
    if (row < 0 || row >= static_cast<int>(games_.size())) {
        return;
    }
    const SavedGameInfo& game = games_[static_cast<std::size_t>(row)];
    const uint32_t totalMinutes = game.elapsedSeconds / 60;
    LobbyPopup::information(
            this, "Resumen de partida",
            QStringLiteral(
                    "%1\nJugador: %2\nModo: %3\nDía: %4\nTiempo de juego: %5h %6m\nEstado: %7")
                    .arg(QString::fromStdString(game.gameName))
                    .arg(QString::fromStdString(game.playerName))
                    .arg(game.isMultiplayer ? QStringLiteral("Multijugador") :
                                              QStringLiteral("Singleplayer"))
                    .arg(game.day)
                    .arg(totalMinutes / 60)
                    .arg(totalMinutes % 60)
                    .arg(game.completed ? QStringLiteral("Completada (no se puede retomar)") :
                                          QStringLiteral("En curso")));
}

void ResumeGameScreen::loadSelected() {
    const int row = gamesList->currentRow();
    if (row < 0 || row >= static_cast<int>(games_.size())) {
        return;
    }
    const SavedGameInfo& game = games_[static_cast<std::size_t>(row)];
    if (game.completed) {
        showSummary();
        return;
    }
    emit resumeRequested(QString::fromStdString(game.inviteCode),
                         QString::fromStdString(game.playerName), game.isMultiplayer);
}
