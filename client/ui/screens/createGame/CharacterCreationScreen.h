#ifndef CHARACTER_CREATION_SCREEN_H
#define CHARACTER_CREATION_SCREEN_H

#include <QLabel>
#include <QResizeEvent>
#include <QStringList>
#include <vector>

#include "render/character/CharacterConfig.h"
#include "render/character/CharacterRenderer.h"
#include "ui/screens/BaseScreen.h"

class AudioManager;
class SpriteLineEdit;
class SpriteButton;
class StyledCheckBox;
class StyledCycle;
class ValueSelectorWidget;

class CharacterCreationScreen: public BaseScreen {
    Q_OBJECT

public:
    explicit CharacterCreationScreen(AudioManager& audioManager, QWidget* parent = nullptr);
    ~CharacterCreationScreen() override = default;

    void onEnter() override;
    void onExit() override;

    // Los mundos que se pueden elegir: los .toml de la carpeta maps/ (sin extensión).
    static QStringList availableMaps();

    // Modo join: pre-llena el nombre y oculta opciones de creación
    void setJoinMode(const QString& playerName);
    void setCreateMode();
signals:
    void tributeMusicChanged(bool indio);

    // maxPlayers es lo que pide el jugador; el servidor lo acota a su propio límite.
    void characterCreated(const CharacterConfig& config, int maxPlayers, bool multiplayer,
                          const QString& mapId, const QString& gameName, bool cheatsEnabled);

protected:
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void confirm();

private:
    StyledCheckBox* multiplayerCheck = nullptr;
    StyledCheckBox* cheatsCheck = nullptr;
    StyledCycle* mapSelector = nullptr;
    bool joinMode = false;
    bool indioPreview = false;
    QString joinPlayerName;
    void selectIndioSolari();
    void updatePreview();
    QPixmap generateCompositeSprite();

    CharacterConfig config;
    CharacterRenderer renderer;
    // UI Controls
    SpriteLineEdit* nameInput = nullptr;
    SpriteLineEdit* gameNameInput = nullptr;
    QLabel* previewLabel = nullptr;
    StyledCycle* maxPlayersInput = nullptr;
    SpriteButton* confirmButton = nullptr;

    ValueSelectorWidget* hairSelector = nullptr;
    ValueSelectorWidget* hairColorSelector = nullptr;
    ValueSelectorWidget* shirtSelector = nullptr;
    ValueSelectorWidget* pantsSelector = nullptr;
    ValueSelectorWidget* hatSelector = nullptr;
    ValueSelectorWidget* accessorySelector = nullptr;

    static const std::vector<int> VALID_HAIR_STYLES;
};

#endif  // CHARACTER_CREATION_SCREEN_H
