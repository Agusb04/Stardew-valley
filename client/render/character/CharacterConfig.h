#ifndef CHARACTER_CONFIG_H
#define CHARACTER_CONFIG_H

#include <QString>

struct CharacterConfig {
    QString name;
    int skinIndex = 0;
    int hairIndex = 0;
    int hairColorIndex = 0;
    int shirtIndex = 0;
    int pantsIndex = 0;
    int hatIndex = 0;
    int accessoryIndex = 0;
};

#endif  // CHARACTER_CONFIG_H
