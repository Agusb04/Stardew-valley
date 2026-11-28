#ifndef UI_CONSTANTS_H
#define UI_CONSTANTS_H

namespace UIPaths {

// Fondos
inline constexpr const char* PANORAMA_BG = "assets/Menu/panorama.png";
// Imagen partida en dos: mitad superior de día y mitad inferior de noche.
inline constexpr const char* DAY_NIGHT_BG = "assets/Menu/Background.png";
inline constexpr const char* SETTINGS_BG = "assets/Menu/SettingsBackground.png";

// UI Buttons y Controles
inline constexpr const char* LOBBY_BUTTONS = "assets/Menu/LobbyButtons.png";
inline constexpr const char* TITLE_BUTTONS = "assets/Menu/title_buttons..png";
inline constexpr const char* CREATE_MAP_BUTTON = "assets/Menu/CreateMapButton.png";
inline constexpr const char* SETTINGS_BUTTON = "assets/Menu/SettingsButton.png";
inline constexpr const char* SETTINGS_LOGIC_BUTTONS = "assets/Menu/SettingsLogicButtons.png";
inline constexpr const char* LOGO = "assets/Menu/Logo.png";
inline constexpr const char* PLAIN_TEXT_INPUT = "assets/Menu/PlainText.png";
inline constexpr const char* MAIL_BACKGROUND = "assets/Menu/mail.png";
inline constexpr const char* SAVED_GAMES_ICON = "assets/Menu/special_orders.png";
inline constexpr const char* MENU_PANEL = "assets/Menu/Panel.png";
inline constexpr const char* MENU_PANEL_LARGE = "assets/Menu/PanelLarge.png";
inline constexpr const char* MENU_PANEL_INNER = "assets/Menu/PanelInner.png";
inline constexpr const char* TITLE_LOGO = "assets/Menu/TitleLogo.png";
inline constexpr const char* VICTORY_TEXT = "assets/Menu/VictoryText.png";

// HUD y ventanas. Compartidos por overlays, sprites del HUD y el render del mundo.
namespace Hud {
inline constexpr const char* CLOCK = "assets/Menu/clock.png";
inline constexpr const char* CHAT_BOX = "assets/Menu/chat_box.png";
inline constexpr const char* MAIL_PANEL = "assets/Menu/MailPanel.png";
inline constexpr const char* EXPRESSION_ALERTED = "assets/Misc/expression_alerted.png";
}  // namespace Hud

// Íconos de ítems y animales: ItemIcon (inventario) y EntityRenderer (suelo) usan los mismos.
namespace Items {
inline constexpr const char* PICKAXE = "assets/Misc/pickaxe.png";
inline constexpr const char* SHOVEL = "assets/Misc/shovel.png";
inline constexpr const char* SWORD = "assets/Misc/sword.png";
inline constexpr const char* BASKET = "assets/Misc/basket.png";
inline constexpr const char* MILK = "assets/Farm/Animals/milk.png";
inline constexpr const char* EGG = "assets/Farm/Animals/egg.png";
inline constexpr const char* COW = "assets/Farm/Animals/Female Cow Brown.png";
inline constexpr const char* CHICKEN = "assets/Farm/Animals/Chicken Red.png";
inline constexpr const char* SOIL_WATERED = "assets/Misc/soil_watered.png";
inline constexpr const char* SOIL_TILLED = "assets/Misc/soil_tilled.png";
}  // namespace Items

namespace Crops {
inline constexpr const char* SPRING_SHEET = "assets/Farm/Crops/Spring Crops.png";
}  // namespace Crops

namespace Caverns {
inline constexpr const char* CHEST = "assets/Caverns/items and trap_animation/chest/chest_1.png";
inline constexpr const char* CHEST_OPEN_PREFIX =
        "assets/Caverns/items and trap_animation/chest/chest_open_";
inline constexpr const char* COIN_PREFIX = "assets/Caverns/items and trap_animation/coin/coin_";
inline constexpr const char* ORE_SHEET = "assets/Caverns/Mining/ore.png";
inline constexpr const char* PEAKS_PATTERN =
        "assets/Caverns/items and trap_animation/peaks/peaks_%1.png";
inline constexpr const char* FLAMETHROWER_PATTERN =
        "assets/Caverns/items and trap_animation/flamethrower/flamethrower_%1_%2.png";

inline constexpr const char* SKELETON_WALK =
        "assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_movement.png";
inline constexpr const char* SKELETON_ATTACK =
        "assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_attack.png";
inline constexpr const char* SKELETON_DEATH =
        "assets/Caverns/Enemies/Skeleton/V1/enemies-skeleton1_death.png";
inline constexpr const char* ORC_DEATH = "assets/Caverns/Enemies/Orcs/Orc_Death.png";
inline constexpr const char* ORC_ATTACK = "assets/Caverns/Enemies/Orcs/Orc_Attack01.png";
inline constexpr const char* VAMPIRE_ATTACK =
        "assets/Caverns/Enemies/Vampire/enemies-vampire_attack.png";
inline constexpr const char* ORC_WALK = "assets/Caverns/Enemies/Orcs/Orc_Walk.png";
inline constexpr const char* VAMPIRE_DEATH =
        "assets/Caverns/Enemies/Vampire/enemies-vampire_death.png";
inline constexpr const char* VAMPIRE_WALK =
        "assets/Caverns/Enemies/Vampire/enemies-vampire_movement.png";
inline constexpr const char* SKULL_FIRE = "assets/Caverns/Enemies/Skull/fire/fire_skull.png";
// La v1 trae píxeles rojos de guía en las esquinas del cuadrado; la v2 está limpia.
inline constexpr const char* SKULL_IDLE_PATTERN =
        "assets/Caverns/Enemies/Skull/Idle/v2/skull_v2_%1.png";
}  // namespace Caverns

namespace Decorations {
inline constexpr const char* CHEST = UIPaths::Caverns::CHEST;
inline constexpr const char* CHAIR = "assets/Misc/spr_deco_chair_01.png";
inline constexpr const char* CRATE_01 = "assets/Misc/spr_deco_crate_01.png";
inline constexpr const char* CRATE_02 = "assets/Misc/spr_deco_crate_02.png";
inline constexpr const char* BARREL_CLOSED = "assets/Misc/spr_deco_barrel_closed.png";
inline constexpr const char* BARREL_SWORDS = "assets/Misc/spr_deco_barrel_swords.png";
inline constexpr const char* BARREL_WATER = "assets/Misc/spr_deco_barrel_water.png";
inline constexpr const char* WELL = "assets/Misc/spr_deco_well.png";
inline constexpr const char* PICTURE_01 = "assets/Misc/spr_deco_picture_01.png";
inline constexpr const char* PICTURE_02 = "assets/Misc/spr_deco_picture_02.png";
inline constexpr const char* FLOWERS_01 = "assets/Misc/spr_deco_flowers_house_01.png";
inline constexpr const char* FLOWERS_02 = "assets/Misc/spr_deco_flowers_house_02.png";
inline constexpr const char* BEAM = "assets/Misc/spr_deco_beam.png";
inline constexpr const char* FENCE = "assets/Misc/spr_deco_fence.png";
inline constexpr const char* STATUE = "assets/Misc/statue.png";
}  // namespace Decorations

}  // namespace UIPaths

#endif  // UI_CONSTANTS_H
