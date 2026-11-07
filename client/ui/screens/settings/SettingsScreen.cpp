#include "SettingsScreen.h"

#include <QVBoxLayout>

#include "common/constants/ui/UIConstants.h"

SettingsScreen::SettingsScreen(QWidget* parent): BaseScreen(parent) {
    // 1. Fondo completo de configuración
    setBackgroundImage(UIPaths::SETTINGS_BG);

    // 2. Layout Principal
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(40, 40, 40, 40);

    // Espacio reservado para los toggles/controles centrales
    mainLayout->addStretch();

    // 3. Botón Volver posicionado abajo a la derecha
    addBackButtonToLayout(mainLayout, ScreenType::MainMenu);
}
