#include "CharacterCreationScreen.h"

#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPen>
#include <QPushButton>
#include <QRect>
#include <QSize>
#include <QVBoxLayout>
#include <vector>

#include "client/audio/AudioManager.h"
#include "client/ui/screens/buttons/SpriteButton.h"
#include "client/ui/screens/joinGame/StyledControls.h"
#include "client/ui/screens/joinGame/ValueSelectorWidget.h"
#include "client/ui/screens/lobby/LobbyPopup.h"
#include "client/ui/utils/SpriteLineEdit.h"
#include "client/ui/utils/SpriteUtils.h"
#include "client/ui/utils/WoodPanel.h"
#include "common/constants/lobby/ProtocolLimits.h"
#include "common/constants/model/CharacterAppearance.h"
#include "common/constants/ui/SpritesSizes.h"
#include "common/constants/ui/UIConstants.h"
#include "ui/utils/UiTheme.h"

namespace {

struct TextFieldSprites {
    QPixmap face;
    QRect full;
    QRect error;
};

// Recorte interior del sprite PlainText, con el borde propio del cliente. Ambos campos de texto
// comparten exactamente el mismo aspecto.
TextFieldSprites textFieldSprites() {
    const QPixmap sheet = SpriteUtils::loadTransparentPixmap(UIPaths::PLAIN_TEXT_INPUT);
    const SpriteUtils::LineEditStateRects states = SpriteUtils::getLineEdit2x2Rects(sheet);
    const QPixmap inside = sheet.copy(states.normal.adjusted(30, 25, -30, -22));
    QPixmap face(inside.size() + QSize(8, 8));
    face.fill(QColor(UiTheme::PARCHMENT));
    QPainter painter(&face);
    painter.drawPixmap(4, 4, inside);
    painter.setPen(QPen(QColor(UiTheme::GOLD), 4));
    painter.drawRoundedRect(face.rect().adjusted(2, 2, -2, -2), 10, 10);
    painter.end();
    return {face, QRect(0, 0, face.width(), face.height()), states.error};
}

}  // namespace

namespace CreateGameScreenConstants {
constexpr int_fast64_t MAX_LENGTH_NAME = ProtocolLimits::MAX_PLAYER_NAME_LENGTH;
constexpr int_fast64_t MAX_LENGTH_GAME_NAME = ProtocolLimits::MAX_GAME_NAME_LENGTH;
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
    setBackgroundImage(UIPaths::PANORAMA_BG);

    // 1. Campos de texto: el nombre del personaje y, al crear, el nombre de la partida.
    const TextFieldSprites sprites = textFieldSprites();
    nameInput = new SpriteLineEdit(sprites.face, sprites.full, sprites.full, sprites.full,
                                   sprites.error, this);
    nameInput->setPlaceholderText("Ingresá tu nombre...");
    nameInput->setMaxLength(CreateGameScreenConstants::MAX_LENGTH_NAME);
    nameInput->setAlignment(Qt::AlignCenter);

    gameNameInput = new SpriteLineEdit(sprites.face, sprites.full, sprites.full, sprites.full,
                                       sprites.error, this);
    gameNameInput->setPlaceholderText("Nombre de la partida (opcional)");
    gameNameInput->setMaxLength(CreateGameScreenConstants::MAX_LENGTH_GAME_NAME);
    gameNameInput->setAlignment(Qt::AlignCenter);

    // 2. Selectores de apariencia modulares
    hairSelector = new ValueSelectorWidget("Pelo:", VALID_HAIR_STYLES, 0, this);
    hairColorSelector = new ValueSelectorWidget("Color:", 8, 0, this);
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

    // Tamaño de la partida: selector ‹ N › como el resto de las opciones.
    QStringList playerCounts;
    for (int i = CreateGameScreenConstants::MIN_PLAYERS;
         i <= CreateGameScreenConstants::MAX_PLAYERS; ++i) {
        playerCounts << QString::number(i);
    }
    maxPlayersInput = new StyledCycle("Jugadores máx.", playerCounts,
                                      CreateGameScreenConstants::DEFAULT_PLAYERS - 1, this);
    multiplayerCheck = new StyledCheckBox("Partida multijugador", this);
    multiplayerCheck->setChecked(false);
    cheatsCheck = new StyledCheckBox("Cheats habilitados", this);
    cheatsCheck->setChecked(true);       // comportamiento actual: los cheats siguen disponibles
    maxPlayersInput->setEnabled(false);  // deshabilitado si no es multiplayer
    connect(maxPlayersInput, &StyledCycle::valueChanged, this, [this](int) { playUiClick(); });

    connect(multiplayerCheck, &StyledCheckBox::toggled, this, [this](bool checked) {
        maxPlayersInput->setEnabled(checked);
        maxPlayersInput->setCurrentIndex(checked ? CreateGameScreenConstants::DEFAULT_PLAYERS - 1 :
                                                   0);
    });

    // Mundo de la partida: los .toml de maps/ con el mismo estilo ‹ nombre ›.
    mapSelector = new StyledCycle("Mundo:", availableMaps(), 0, this);
    // 3. Marco exterior (sin tocar) y título con tipografía serif.
    auto* panel = new WoodPanel(this);
    panel->setFixedSize(1500, 860);
    auto* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(110, 120, 110, 60);
    panelLayout->setSpacing(14);

    auto* columns = new QHBoxLayout();
    columns->setSpacing(30);
    columns->setStretch(0, 1);
    columns->setStretch(1, 0);
    columns->setStretch(2, 0);

    auto* leftColumn = new QVBoxLayout();
    leftColumn->setSpacing(10);

    auto addSection = [&](const QString& text) {
        auto* section = new QLabel(text, panel);
        UiTheme::applySection(section);
        leftColumn->addSpacing(6);
        leftColumn->addWidget(section, 0, Qt::AlignLeft);
        auto* separator = new QFrame(panel);
        separator->setFrameShape(QFrame::HLine);
        separator->setStyleSheet("color: #b87333;");
        leftColumn->addWidget(separator);
    };

    // Columna izquierda: configuración.
    nameInput->setFixedSize(480, 81);  // proporción del recorte interior + borde (731x123)
    gameNameInput->setFixedSize(480, 81);
    leftColumn->addSpacing(20);  // margen superior dentro del pergamino
    leftColumn->addWidget(nameInput, 0, Qt::AlignLeft);

    addSection("APARIENCIA");
    auto* appearanceGrid = new QGridLayout();
    appearanceGrid->setHorizontalSpacing(18);
    appearanceGrid->setVerticalSpacing(10);
    appearanceGrid->addWidget(hairSelector, 0, 0);
    appearanceGrid->addWidget(hairColorSelector, 0, 1);
    appearanceGrid->addWidget(shirtSelector, 1, 0);
    appearanceGrid->addWidget(pantsSelector, 1, 1);
    appearanceGrid->addWidget(hatSelector, 2, 0);
    appearanceGrid->addWidget(accessorySelector, 2, 1);
    leftColumn->addLayout(appearanceGrid);

    addSection("PARTIDA");
    leftColumn->addWidget(gameNameInput, 0, Qt::AlignLeft);
    leftColumn->addWidget(multiplayerCheck, 0, Qt::AlignLeft);
    leftColumn->addWidget(cheatsCheck, 0, Qt::AlignLeft);
    leftColumn->addWidget(maxPlayersInput, 0, Qt::AlignLeft);
    leftColumn->addWidget(mapSelector, 0, Qt::AlignLeft);
    leftColumn->addStretch();
    columns->addLayout(leftColumn);

    // Columna central: preview en tiempo real.
    auto* centerColumn = new QVBoxLayout();
    auto* previewTitle = new QLabel("PREVIEW", panel);
    previewTitle->setAlignment(Qt::AlignCenter);
    UiTheme::applyLabel(previewTitle, 14, true);
    centerColumn->addWidget(previewTitle, 0, Qt::AlignCenter);

    previewLabel = new QLabel(panel);
    previewLabel->setFixedSize(340, 340);
    previewLabel->setAlignment(Qt::AlignCenter);
    previewLabel->setStyleSheet("background: #f2d9a0; border: 3px solid #b87333; "
                                "border-radius: 12px;");
    centerColumn->addWidget(previewLabel, 0, Qt::AlignHCenter);

    // Botón conmemorativo justo debajo del preview, centrado respecto a la caja.
    auto* tributeButton = new QPushButton("★ Personaje en conmemoración", panel);
    UiTheme::applyButton(tributeButton, 13);
    tributeButton->setToolTip("El Indio Solari — música ambiental especial");
    connect(tributeButton, &QPushButton::clicked, this,
            &CharacterCreationScreen::selectIndioSolari);
    centerColumn->addWidget(tributeButton, 0, Qt::AlignHCenter);

    centerColumn->addStretch();
    columns->addLayout(centerColumn);

    // Columna derecha: botón NEW centrado, dentro del área pergamino por layout.
    auto* rightColumn = new QVBoxLayout();
    rightColumn->addStretch();
    const SpriteUtils::ButtonStateRects confirmRects = SpriteUtils::getLobbyButtonRects(0);
    confirmButton =
            new SpriteButton(UIPaths::LOBBY_BUTTONS, confirmRects.normal, confirmRects.hover,
                             confirmRects.pressed, confirmRects.disabled, panel);
    confirmButton->setFixedSize(220, 152);
    rightColumn->addWidget(confirmButton, 0, Qt::AlignHCenter);
    rightColumn->addStretch();
    columns->addLayout(rightColumn);
    connect(confirmButton, &QPushButton::clicked, this, &CharacterCreationScreen::confirm);

    panelLayout->addLayout(columns);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 20, 40, 20);
    mainLayout->addStretch();
    mainLayout->addWidget(panel, 0, Qt::AlignCenter);
    addBackButtonToLayout(mainLayout, ScreenType::MainMenu);
    mainLayout->addStretch();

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
    const QStringList maps = availableMaps();
    const int previousIndex = maps.indexOf(previous);
    mapSelector->setOptions(maps, previousIndex >= 0 ? previousIndex : 0);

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
        gameNameInput->clear();
        gameNameInput->setVisible(false);  // el nombre lo eligió quien creó la partida
        cheatsCheck->setVisible(false);
        multiplayerCheck->setVisible(false);
        maxPlayersInput->setVisible(false);
        mapSelector->setVisible(false);
    } else {
        nameInput->setText("");
        nameInput->setReadOnly(false);
        gameNameInput->clear();
        gameNameInput->setVisible(true);
        cheatsCheck->setVisible(true);
        cheatsCheck->setChecked(true);
        multiplayerCheck->setVisible(true);
        maxPlayersInput->setVisible(true);
        mapSelector->setVisible(true);
        multiplayerCheck->setChecked(false);
        maxPlayersInput->setEnabled(false);
        maxPlayersInput->setCurrentIndex(CreateGameScreenConstants::DEFAULT_PLAYERS - 1);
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
        LobbyPopup::warning(this, QStringLiteral("Stardew Valley"),
                            QStringLiteral("Elegí camisa y pantalón antes de continuar."));
        return;
    }

    emit characterCreated(config, maxPlayersInput->currentText().toInt(),
                          multiplayerCheck->isChecked(), mapSelector->currentText(),
                          gameNameInput->text().trimmed(), cheatsCheck->isChecked());
}
