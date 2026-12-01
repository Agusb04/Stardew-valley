#ifndef INVITE_CODE_FORMAT_H
#define INVITE_CODE_FORMAT_H

#include <cstddef>
#include <string_view>

namespace InviteCodeFormat {

inline constexpr std::string_view ALPHABET = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
inline constexpr std::size_t LENGTH = 6;
}  // namespace InviteCodeFormat

#endif  // INVITE_CODE_FORMAT_H
