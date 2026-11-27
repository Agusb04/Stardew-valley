#ifndef MAIN_MENU_SCREEN_H
#define MAIN_MENU_SCREEN_H

#include "ui/screens/BaseScreen.h"

class AudioManager;
class SpriteButton;

class MainMenuScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit MainMenuScreen(AudioManager& audioManager, QWidget* parent = nullptr);
    ~MainMenuScreen() override = default;

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void positionSettingsButton();

private slots:
    void newGame();
    void showLobby();
    void resumeGame();
    void openEditor();
    void exitApp();
    void showSettings();

private:
    SpriteButton* newGameButton;
    SpriteButton* lobbyButton;
    SpriteButton* resumeButton;
    SpriteButton* editorButton;
    SpriteButton* exitButton;
    SpriteButton* settingsButton;
};

#endif  // MAIN_MENU_SCREEN_H
