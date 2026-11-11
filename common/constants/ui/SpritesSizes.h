#ifndef SPRITES_SIZES_H
#define SPRITES_SIZES_H
constexpr const char* BODY_SHEET_PATH =
        "assets/Characters/StardewValley/StardewValley_Character_Farmer Base.png";
constexpr const char* SHIRT_SHEET_PATH =
        "assets/Characters/StardewValley/StardewValley_Character_Shirts.png";
constexpr const char* PANTS_SHEET_PATH =
        "assets/Characters/StardewValley/StardewValley_Character_Pants.png";
constexpr const char* HAIR_SHEET_PATH =
        "assets/Characters/StardewValley/StardewValley_Character_Hairstyles.png";
constexpr const char* HATS_SHEET_PATH =
        "assets/Characters/StardewValley/StardewValley_Character_Hats.png";
constexpr const char* ACCESSORIES_SHEET_PATH =
        "assets/Characters/StardewValley/StardewValley_Character_Accessories.png";

constexpr int BODY_OFFSET_X = 0;
constexpr int BODY_OFFSET_Y = 0;

constexpr int PANTS_OFFSET_X = 0;
constexpr int PANTS_OFFSET_Y = 0;

constexpr int SHIRT_OFFSET_X = 4;
constexpr int SHIRT_OFFSET_Y = 15;

constexpr int HAIR_OFFSET_X = 0;
constexpr int HAIR_OFFSET_Y = 0;

constexpr int HAT_OFFSET_X = -2;
constexpr int HAT_OFFSET_Y = -2;

constexpr int ACCESSORY_OFFSET_X = 0;
constexpr int ACCESSORY_OFFSET_Y = 2;

// Configuración de Pantalones
constexpr int PANTS_STYLES = 16;
constexpr int PANTS_STYLES_PER_ROW = 10;
constexpr int PANTS_STYLE_WIDTH = 192;
constexpr int PANTS_STYLE_HEIGHT = 688;
constexpr int PANTS_FRAME_WIDTH = 16;
constexpr int PANTS_FRAME_HEIGHT = 32;

// Configuración de Camisas
constexpr int TOTAL_SHIRTS = 128;
constexpr int SHIRT_COLS_PER_ROW = 16;
constexpr int ROWS_PER_SHIRT = 4;
constexpr int SHIRT_FRAME_WIDTH = 8;
constexpr int SHIRT_FRAME_HEIGHT = 8;

// Configuración de Peinados
constexpr int HAIR_W = 16;
constexpr int HAIR_H = 32;
constexpr int TOTAL_HAIRS = 80;

// Configuración de Sombreros
constexpr int HAT_W = 20;
constexpr int HAT_H = 20;
constexpr int TOTAL_HATS = 120;
constexpr int HATS_PER_ROW = 12;
constexpr int HATS_PER_COL = 4;

// Configuración de Accesorios
constexpr int ACCESSORY_W = 16;
constexpr int ACCESSORY_H = 16;
constexpr int TOTAL_ACCESSORIES = 32;
constexpr int ACCESSORIES_PER_ROW = 8;

// Desplazamientos verticales en la hoja según la dirección
constexpr int BODY_FRONT_OFFSET_Y = 0;
constexpr int BODY_SIDE_OFFSET_Y = 32;
constexpr int BODY_BACK_OFFSET_Y = 64;

constexpr int PANTS_SIDE_OFFSET_Y = 32;
constexpr int PANTS_BACK_OFFSET_Y = 64;

constexpr int SHIRT_SIDE_OFFSET_Y = 8;   // perfil derecho
constexpr int SHIRT_LEFT_OFFSET_Y = 16;  // perfil izquierdo
constexpr int SHIRT_BACK_OFFSET_Y = 24;

#endif  // SPRITES_SIZES_H
