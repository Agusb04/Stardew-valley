#include "CharacterCreationScreen.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <vector>

#include "client/audio/AudioManager.h"
#include "client/ui/screens/buttons/SpriteButton.h"
#include "client/ui/screens/joinGame/ValueSelectorWidget.h"
#include "client/ui/utils/SpriteLineEdit.h"
#include "client/ui/utils/SpriteUtils.h"
#include "common/constants/lobby/ProtocolLimits.h"
#include "common/constants/ui/SpritesSizes.h"
#include "common/constants/ui/UIConstants.h"

namespace CreateGameScreenConstants {
constexpr int_fast64_t MAX_LENGTH_NAME = ProtocolLimits::MAX_PLAYER_NAME_LENGTH;
constexpr int MIN_PLAYERS = 1;
constexpr int MAX_PLAYERS = 8;
constexpr int DEFAULT_PLAYERS = 4;
constexpr const char* SELECTOR_CLICK_SOUND = "assets/Audio/SFX/selector_click.wav";
}  // namespace CreateGameScreenConstants

// Lista de índices válidos (no transparentes) en la textura Hairstyles.png
const std::vector<int> CharacterCreationScreen::VALID_HAIR_STYLES = {
        0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17,  18,  19, 20, 21,
        22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39,  40,  41, 42, 43,
        44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61,  62,  64, 65, 66,
        67, 68, 69, 70, 71, 80, 81, 82, 83, 84, 85, 86, 87, 96, 97, 98, 99, 101, 102, 103};

CharacterCreationScreen::CharacterCreationScreen(AudioManager& audioManager, QWidget* parent):
        BaseScreen(parent), audioManager(audioManager) {
    setBackgroundImage(UIPaths::SETTINGS_BG);

    // 1. Campo de texto para el Nombre
    nameInput = new SpriteLineEdit(UIPaths::PLAIN_TEXT_INPUT, this);
    nameInput->setPlaceholderText("Nombre de Personaje");
    nameInput->setMaxLength(CreateGameScreenConstants::MAX_LENGTH_NAME);
    nameInput->setAlignment(Qt::AlignCenter);

    // 2. Selectores de apariencia modulares
    hairSelector = new ValueSelectorWidget("Peinado:", VALID_HAIR_STYLES, 0, this);
    shirtSelector = new ValueSelectorWidget("Camisa:", TOTAL_SHIRTS, config.shirtIndex, this);
    pantsSelector = new ValueSelectorWidget("Pantalón:", PANTS_STYLES, config.pantsIndex, this);
    hatSelector = new ValueSelectorWidget("Sombrero:", TOTAL_HATS, config.hatIndex, this);
    accessorySelector =
            new ValueSelectorWidget("Accesorio:", TOTAL_ACCESSORIES, config.accessoryIndex, this);

    connect(hairSelector, &ValueSelectorWidget::valueChanged, this, [this](int val) {
        this->audioManager.playSound(CreateGameScreenConstants::SELECTOR_CLICK_SOUND);
        config.hairIndex = val;
        updatePreview();
    });
    connect(shirtSelector, &ValueSelectorWidget::valueChanged, this, [this](int val) {
        this->audioManager.playSound(CreateGameScreenConstants::SELECTOR_CLICK_SOUND);
        config.shirtIndex = val;
        updatePreview();
    });
    connect(pantsSelector, &ValueSelectorWidget::valueChanged, this, [this](int val) {
        this->audioManager.playSound(CreateGameScreenConstants::SELECTOR_CLICK_SOUND);
        config.pantsIndex = val;
        updatePreview();
    });
    connect(hatSelector, &ValueSelectorWidget::valueChanged, this, [this](int val) {
        this->audioManager.playSound(CreateGameScreenConstants::SELECTOR_CLICK_SOUND);
        config.hatIndex = val;
        updatePreview();
    });
    connect(accessorySelector, &ValueSelectorWidget::valueChanged, this, [this](int val) {
        this->audioManager.playSound(CreateGameScreenConstants::SELECTOR_CLICK_SOUND);
        config.accessoryIndex = val;
        updatePreview();
    });

    // Tamaño de la partida que se va a crear (el servidor puede acotarlo)
    maxPlayersInput = new QSpinBox(this);
    maxPlayersInput->setRange(CreateGameScreenConstants::MIN_PLAYERS,
                              CreateGameScreenConstants::MAX_PLAYERS);
    maxPlayersInput->setValue(CreateGameScreenConstants::DEFAULT_PLAYERS);
    maxPlayersInput->setPrefix("Jugadores máx.: ");

    // 3. Cuadro de Previsualización (con tamaño dinámico)
    previewLabel = new QLabel(this);
    previewLabel->setMinimumSize(200, 200);
    previewLabel->setAlignment(Qt::AlignCenter);
    previewLabel->setStyleSheet(
            "border: 3px solid #b87333; background: #ffedd1; border-radius: 12px;");

    // 4. Layout Izquierdo (Formulario)
    QVBoxLayout* formLayout = new QVBoxLayout();
    formLayout->setSpacing(12);
    formLayout->addWidget(nameInput, 0, Qt::AlignCenter);
    formLayout->addWidget(hairSelector, 0, Qt::AlignCenter);
    formLayout->addWidget(shirtSelector, 0, Qt::AlignCenter);
    formLayout->addWidget(pantsSelector, 0, Qt::AlignCenter);
    formLayout->addWidget(hatSelector, 0, Qt::AlignCenter);
    formLayout->addWidget(accessorySelector, 0, Qt::AlignCenter);
    formLayout->addWidget(maxPlayersInput, 0, Qt::AlignCenter);

    // 5. Botón de Confirmación
    QPixmap buttonsSheet = SpriteUtils::loadTransparentPixmap(UIPaths::LOBBY_BUTTONS);
    SpriteUtils::ButtonStateRects confirmRects = SpriteUtils::getGrid3x4Rects(buttonsSheet, 0);

    confirmButton =
            new SpriteButton(UIPaths::LOBBY_BUTTONS, confirmRects.normal, confirmRects.hover,
                             confirmRects.pressed, confirmRects.disabled, this);
    confirmButton->setFixedSize(220, 45);
    connect(confirmButton, &QPushButton::clicked, this, &CharacterCreationScreen::confirm);

    formLayout->addWidget(confirmButton, 0, Qt::AlignCenter);

    // 6. Layout Central (Formulario + Preview)
    QHBoxLayout* centerLayout = new QHBoxLayout();
    centerLayout->setSpacing(40);
    centerLayout->addLayout(formLayout);
    centerLayout->addWidget(previewLabel, 0, Qt::AlignCenter);

    // 7. Layout Principal
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(60, 40, 60, 40);
    mainLayout->addStretch();
    mainLayout->addLayout(centerLayout);
    mainLayout->addStretch();

    addBackButtonToLayout(mainLayout, ScreenType::MainMenu);

    // Inicializar pelo seleccionado
    config.hairIndex = hairSelector->currentValue();
    updatePreview();
}

void CharacterCreationScreen::onEnter() { nameInput->setFocus(Qt::OtherFocusReason); }

void CharacterCreationScreen::resizeEvent(QResizeEvent* event) {
    BaseScreen::resizeEvent(event);
    updatePreview();
}

void CharacterCreationScreen::updatePreview() {
    QPixmap composite = generateCompositeSprite();

    int targetSide = qMin(previewLabel->width(), previewLabel->height()) - 16;
    if (targetSide <= 0) {
        targetSide = 220;
    }

    previewLabel->setPixmap(
            composite.scaled(targetSide, targetSide, Qt::KeepAspectRatio, Qt::FastTransformation));
}

QPixmap CharacterCreationScreen::generateCompositeSprite() { return renderer.compose(config); }

void CharacterCreationScreen::confirm() {
    config.name = nameInput->text().trimmed();

    if (config.name.isEmpty()) {
        nameInput->setErrorState(true);
        return;
    }

    nameInput->setErrorState(false);
    emit characterCreated(config, maxPlayersInput->value());
}
