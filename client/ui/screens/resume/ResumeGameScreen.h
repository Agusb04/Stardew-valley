#ifndef RESUME_GAME_SCREEN_H
#define RESUME_GAME_SCREEN_H

#include <QListWidget>
#include <QString>
#include <vector>

#include "common/constants/lobby/GameInfo.h"
#include "ui/screens/BaseScreen.h"

class QLabel;
class QPushButton;

// Listado de partidas guardadas en disco (botón "Retomar una partida" del menú).
class ResumeGameScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit ResumeGameScreen(QWidget* parent = nullptr);

    void onEnter() override;
    void setGames(const std::vector<SavedGameInfo>& games);

signals:
    void refreshRequested();
    void resumeRequested(const QString& inviteCode, const QString& playerName, bool multiplayer);

private slots:
    void loadSelected();
    void showSummary();
    void onSelectionChanged();
    void updatePreview();

private:
    QListWidget* gamesList = nullptr;
    QLabel* previewLabel = nullptr;
    SpriteButton* loadButton = nullptr;
    QPushButton* summaryButton = nullptr;
    std::vector<SavedGameInfo> games_;
};

#endif  // RESUME_GAME_SCREEN_H
