#include "CharacterCreationScreen.h"

#include <QCoreApplication>
#include <QDir>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <vector>

#include "client/audio/AudioManager.h"
#include "client/ui/screens/buttons/SpriteButton.h"
#include "client/ui/screens/joinGame/ValueSelectorWidget.h"
#include "client/ui/utils/SpriteLineEdit.h"
#include "client/ui/utils/SpriteUtils.h"
#include "common/constants/lobby/ProtocolLimits.h"
#include "common/constants/model/CharacterAppearance.h"
#include "common/constants/ui/SpritesSizes.h"
#include "common/constants/ui/UIConstants.h"

namespace CreateGameScreenConstants {
constexpr int_fast64_t MAX_LENGTH_NAME = ProtocolLimits::MAX_PLAYER_NAME_LENGTH;
constexpr int MIN_PLAYERS = 1;
constexpr int MAX_PLAYERS = 8;
constexpr int DEFAULT_PLAYERS = 4;
const char* const FALLBACK_MAP = "mundo_ejemplo";
}  // namespace CreateGameScreenConstants

const std::vector<int> CharacterCreationScreen::VALID_HAIR_STYLES = {
        0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17,  18,  19, 20, 21,
        22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39,  40,  41, 42, 43,
        44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61,  62,  64, 65, 66,
        67, 68, 69, 70, 71, 80, 81, 82, 83, 84, 85, 86, 87, 96, 97, 98, 99, 101, 102, 103};

CharacterCreationScreen::CharacterCreationScreen(AudioManager& audioManager, QWidget* parent):
        BaseScreen(parent, &audioManager) {
    setBackgroundImage(UIPaths::SETTINGS_BG);

    // 1. Campo de texto para el Nombre
    nameInput = new SpriteLineEdit(UIPaths::PLAIN_TEXT_INPUT, this);
    nameInput->setPlaceholderText("Nombre de Personaje");
    nameInput->setMaxLength(CreateGameScreenConstants::MAX_LENGTH_NAME);
    nameInput->setAlignment(Qt::AlignCenter);

    // 2. Selectores de apariencia modulares
    hairSelector = new ValueSelectorWidget("Peinado:", VALID_HAIR_STYLES, 0, this);
    hairColorSelector = new ValueSelectorWidget("Color de pelo:", 8, 0, this);
    shirtSelector = new ValueSelectorWidget("Camisa:", TOTAL_SHIRTS, config.shirtIndex, this);
    pantsSelector = new ValueSelectorWidget("Pantalón:", PANTS_STYLES, config.pantsIndex, this);
    hatSelector = new ValueSelectorWidget("Sombrero:", TOTAL_HATS, config.hatIndex, this);
    accessorySelector =
            new ValueSelectorWidget("Accesorio:", TOTAL_ACCESSORIES, config.accessoryIndex, this);

    connect(hairSelector, &ValueSelectorWidget::valueChanged, this, [this](int val) {
        playUiClick();
        config.hairIndex = val;
        updatePreview();
    });
    connect(hairColorSelector, &ValueSelectorWidget::valueChanged, this, [this](int val) {
        config.hairColorIndex = val;
        updatePreview();
    });
    connect(shirtSelector, &ValueSelectorWidget::valueChanged, this, [this](int val) {
        playUiClick();
        config.shirtIndex = val;
        updatePreview();
    });
    connect(pantsSelector, &ValueSelectorWidget::valueChanged, this, [this](int val) {
        playUiClick();
        config.pantsIndex = val;
        updatePreview();
    });
    connect(hatSelector, &ValueSelectorWidget::valueChanged, this, [this](int val) {
        playUiClick();
        config.hatIndex = val;
        updatePreview();
    });
    connect(accessorySelector, &ValueSelectorWidget::valueChanged, this, [this](int val) {
        playUiClick();
        config.accessoryIndex = val;
        updatePreview();
    });

    // Tamaño de la partida que se va a crear (el servidor puede acotarlo)
    maxPlayersInput = new QSpinBox(this);
    maxPlayersInput->setRange(CreateGameScreenConstants::MIN_PLAYERS,
                              CreateGameScreenConstants::MAX_PLAYERS);
    maxPlayersInput->setValue(CreateGameScreenConstants::DEFAULT_PLAYERS);
    maxPlayersInput->setPrefix("Jugadores máx.: ");
    multiplayerCheck = new QCheckBox("Partida multijugador", this);
    multiplayerCheck->setChecked(false);
    maxPlayersInput->setEnabled(false);  // deshabilitado si no es multiplayer
    connect(maxPlayersInput, QOverload<int>::of(&QSpinBox::valueChanged), this,
            [this](int) { playUiClick(); });

    connect(multiplayerCheck, &QCheckBox::toggled, this, [this](bool checked) {
        maxPlayersInput->setEnabled(checked);
        if (!checked) {
            maxPlayersInput->setValue(1);  // single player = 1 jugador
        } else {
            maxPlayersInput->setValue(CreateGameScreenConstants::DEFAULT_PLAYERS);
        }
    });
    // Mundo de la partida (los .toml de maps/); el servidor tiene que tener el mismo archivo.
    mapSelector = new QComboBox(this);
    mapSelector->addItems(availableMaps());

    connect(multiplayerCheck, &QCheckBox::toggled, this, [this](bool checked) {
        maxPlayersInput->setEnabled(checked);
        if (!checked) {
            maxPlayersInput->setValue(1);  // single player = 1 jugador
        } else {
            maxPlayersInput->setValue(CreateGameScreenConstants::DEFAULT_PLAYERS);
        }
    });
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
    formLayout->addWidget(hairColorSelector, 0, Qt::AlignCenter);
    formLayout->addWidget(shirtSelector, 0, Qt::AlignCenter);
    formLayout->addWidget(pantsSelector, 0, Qt::AlignCenter);
    formLayout->addWidget(hatSelector, 0, Qt::AlignCenter);
    formLayout->addWidget(accessorySelector, 0, Qt::AlignCenter);
    formLayout->addWidget(maxPlayersInput, 0, Qt::AlignCenter);
    formLayout->addWidget(multiplayerCheck, 0, Qt::AlignCenter);
    formLayout->addWidget(mapSelector, 0, Qt::AlignCenter);

    // 5. Botón de Confirmación
    QPixmap buttonsSheet = SpriteUtils::loadTransparentPixmap(UIPaths::LOBBY_BUTTONS);
    SpriteUtils::ButtonStateRects confirmRects = SpriteUtils::getGrid3x5Rects(buttonsSheet, 0);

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
    // Use the same layered sprites and selectors as the rest of the characters.
    auto* previewLayout = new QVBoxLayout();
    previewLayout->addWidget(previewLabel, 0, Qt::AlignCenter);
    auto* tributeButton = new QPushButton("Elegir personaje en conmemoración", this);
    tributeButton->setStyleSheet(
            "QPushButton { background: #b87333; color: white; font-weight: bold; "
            "border: 2px solid #754522; border-radius: 6px; padding: 10px; }"
            "QPushButton:hover { background: #d98236; }");
    tributeButton->setToolTip("El Indio Solari — música ambiental especial");
    connect(tributeButton, &QPushButton::clicked, this,
            &CharacterCreationScreen::selectIndioSolari);
    previewLayout->addWidget(tributeButton, 0, Qt::AlignCenter);
    centerLayout->addLayout(previewLayout);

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

QStringList CharacterCreationScreen::availableMaps() {
    const QStringList dirs = {QCoreApplication::applicationDirPath() + "/maps",
                              QDir::currentPath() + "/maps"};
    for (const QString& dir: dirs) {
        QStringList names;
        const QFileInfoList files = QDir(dir).entryInfoList({"*.toml"}, QDir::Files, QDir::Name);
        for (const QFileInfo& file: files) {
            names << file.completeBaseName();
        }
        if (!names.isEmpty())
            return names;
    }
    return {CreateGameScreenConstants::FALLBACK_MAP};
}

void CharacterCreationScreen::onEnter() {
    // La carpeta puede haber cambiado (un mapa nuevo del editor): se vuelve a listar.
    const QString previous = mapSelector->currentText();
    mapSelector->clear();
    mapSelector->addItems(availableMaps());
    const int previousIndex = mapSelector->findText(previous);
    if (previousIndex >= 0)
        mapSelector->setCurrentIndex(previousIndex);

    config = CharacterConfig{};
    nameInput->setErrorState(false);
    hairSelector->setValue(0);
    hairColorSelector->setValue(0);
    shirtSelector->setValue(0);
    pantsSelector->setValue(0);
    hatSelector->setValue(0);
    accessorySelector->setValue(0);
    updatePreview();

    if (joinMode) {
        nameInput->setText(joinPlayerName);
        nameInput->setReadOnly(true);
        multiplayerCheck->setVisible(false);
        maxPlayersInput->setVisible(false);
        mapSelector->setVisible(false);  // el mapa ya lo eligió quien creó la partida
    } else {
        nameInput->setText("");
        nameInput->setReadOnly(false);
        multiplayerCheck->setVisible(true);
        maxPlayersInput->setVisible(true);
        mapSelector->setVisible(true);
        multiplayerCheck->setChecked(false);
        maxPlayersInput->setEnabled(false);
        maxPlayersInput->setValue(CreateGameScreenConstants::DEFAULT_PLAYERS);
    }
    nameInput->setFocus(Qt::OtherFocusReason);
}

void CharacterCreationScreen::setJoinMode(const QString& playerName) {
    joinMode = true;
    joinPlayerName = playerName;
}

void CharacterCreationScreen::setCreateMode() {
    joinMode = false;
    joinPlayerName.clear();
}
void CharacterCreationScreen::onExit() {
    config = CharacterConfig{};
    if (indioPreview) {
        indioPreview = false;
        emit tributeMusicChanged(false);
    }
}
void CharacterCreationScreen::resizeEvent(QResizeEvent* event) {
    BaseScreen::resizeEvent(event);
    updatePreview();
}

void CharacterCreationScreen::selectIndioSolari() {
    playUiClick();
    const auto& preset = CharacterPresets::INDIO_SOLARI;
    config.skinIndex = preset.skinIndex;
    config.hairIndex = preset.hairIndex;
    config.hairColorIndex = preset.hairColorIndex;
    config.shirtIndex = preset.shirtIndex;
    config.pantsIndex = preset.pantsIndex;
    config.hatIndex = preset.hatIndex;
    config.accessoryIndex = preset.accessoryIndex;

    hairSelector->setValue(config.hairIndex);
    hairColorSelector->setValue(config.hairColorIndex);
    shirtSelector->setValue(config.shirtIndex);
    pantsSelector->setValue(config.pantsIndex);
    hatSelector->setValue(config.hatIndex);
    accessorySelector->setValue(config.accessoryIndex);
    // On joining, the name belongs to the existing lobby request.
    if (!joinMode) {
        nameInput->setText("El Indio Solari");
        nameInput->setErrorState(false);
    }
    updatePreview();
}

void CharacterCreationScreen::updatePreview() {
    const CharacterAppearance appearance{
            static_cast<uint8_t>(config.skinIndex),      static_cast<uint8_t>(config.hairIndex),
            static_cast<uint8_t>(config.hairColorIndex), static_cast<uint8_t>(config.shirtIndex),
            static_cast<uint8_t>(config.pantsIndex),     static_cast<uint8_t>(config.hatIndex),
            static_cast<uint8_t>(config.accessoryIndex)};
    const bool indio = CharacterPresets::isIndioSolari(appearance);
    if (indioPreview != indio) {
        indioPreview = indio;
        emit tributeMusicChanged(indio);
    }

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
    playUiClick();
    config.name = nameInput->text().trimmed();

    if (config.name.isEmpty()) {
        nameInput->setErrorState(true);
        return;
    }

    nameInput->setErrorState(false);

    if (config.shirtIndex <= 0 || config.pantsIndex <= 0) {
        QMessageBox::warning(this, QStringLiteral("Stardew Valley"),
                             QStringLiteral("Elegí camisa y pantalón antes de continuar."));
        return;
    }

    emit characterCreated(config, maxPlayersInput->value(), multiplayerCheck->isChecked(),
                          mapSelector->currentText());
}
