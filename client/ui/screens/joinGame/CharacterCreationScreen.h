#ifndef CHARACTER_CREATION_SCREEN_H
#define CHARACTER_CREATION_SCREEN_H

#include <QLabel>
#include <QResizeEvent>
#include <QSpinBox>
#include <vector>

#include "CharacterConfig.h"
#include "character/CharacterRenderer.h"
#include "ui/screens/BaseScreen.h"

class AudioManager;
class SpriteLineEdit;
class SpriteButton;
class ValueSelectorWidget;

class CharacterCreationScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit CharacterCreationScreen(AudioManager& audioManager, QWidget* parent = nullptr);
    ~CharacterCreationScreen() override = default;

    void onEnter() override;

signals:
    // maxPlayers es lo que pide el jugador; el servidor lo acota a su propio límite.
    void characterCreated(const CharacterConfig& config, int maxPlayers);

protected:
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void confirm();

private:
    void updatePreview();
    QPixmap generateCompositeSprite();

    CharacterConfig config;
    CharacterRenderer renderer;
    AudioManager& audioManager;

    // UI Controls
    SpriteLineEdit* nameInput = nullptr;
    QLabel* previewLabel = nullptr;
    QSpinBox* maxPlayersInput = nullptr;
    SpriteButton* confirmButton = nullptr;

    ValueSelectorWidget* hairSelector = nullptr;
    ValueSelectorWidget* shirtSelector = nullptr;
    ValueSelectorWidget* pantsSelector = nullptr;
    ValueSelectorWidget* hatSelector = nullptr;
    ValueSelectorWidget* accessorySelector = nullptr;

    static const std::vector<int> VALID_HAIR_STYLES;
};

#endif  // CHARACTER_CREATION_SCREEN_H
