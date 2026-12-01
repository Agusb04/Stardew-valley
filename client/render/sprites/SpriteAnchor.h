#ifndef SPRITE_ANCHOR_H
#define SPRITE_ANCHOR_H

namespace SpriteAnchor {

inline int feetY(int anchorY, int tilePx) { return anchorY + tilePx / 2; }

}  // namespace SpriteAnchor

#endif  // SPRITE_ANCHOR_H
