#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

namespace GD3D11ExitFix {

struct Image {
    std::span<std::uint8_t> bytes;
    std::uint32_t timestamp = 0;
};

inline constexpr std::uint32_t GameTimestamp = 0x3F966D87;
inline constexpr std::size_t GameImageSize = 0x752000;
inline constexpr std::size_t GameExitRva = 0x3D12BA;
inline constexpr std::size_t GameQuitRva = 0x256B4;
inline constexpr std::array<std::uint8_t, 7> GameQuitCode{
    0x6A, 0x00, 0xE8, 0xFF, 0xBB, 0x3A, 0x00
};
inline constexpr std::array<std::uint8_t, 8> GameExitPrologue{
    0x6A, 0x00, 0x6A, 0x00, 0xFF, 0x74, 0x24, 0x0C
};
inline constexpr std::size_t GameQuitReturnRva = GameQuitRva + GameQuitCode.size();

inline constexpr std::uint32_t RendererTimestamp = 0x6AF6C433;
inline constexpr std::size_t RendererImageSize = 0x625000;
inline constexpr std::size_t MorphReleaseRva = 0x416B6F;
inline constexpr std::size_t MorphBranchOffset = 8;
inline constexpr std::uint8_t JumpIfZero = 0x74, Jump = 0xEB;
inline constexpr std::array<std::uint8_t, 25> MorphReleaseCode{
    0x8B, 0x8F, 0x8C, 0x00, 0x00, 0x00, 0x85, 0xC9, JumpIfZero, 0x0F,
    0x83, 0x41, 0x04, 0xFF, 0x75, 0x09, 0x8B, 0x01, 0x6A, 0x01,
    0x8B, 0x40, 0x0C, 0xFF, 0xD0
};
static_assert(MorphBranchOffset + 2 + MorphReleaseCode[MorphBranchOffset + 1] == MorphReleaseCode.size());

template<std::size_t N>
bool MatchesAt(Image image, std::size_t offset, const std::array<std::uint8_t, N>& signature) {
    return offset <= image.bytes.size() && N <= image.bytes.size() - offset
        && std::memcmp(image.bytes.data() + offset, signature.data(), N) == 0;
}

inline std::uint8_t* FindGameExit(Image game) {
    if (game.timestamp != GameTimestamp || game.bytes.size() != GameImageSize) return nullptr;
    if (!MatchesAt(game, GameQuitRva, GameQuitCode) || !MatchesAt(game, GameExitRva, GameExitPrologue)) return nullptr;
    return game.bytes.data() + GameExitRva;
}

inline std::uint8_t* FindMorphReleaseBranch(Image renderer) {
    if (renderer.timestamp != RendererTimestamp || renderer.bytes.size() != RendererImageSize) return nullptr;
    if (!MatchesAt(renderer, MorphReleaseRva, MorphReleaseCode)) return nullptr;
    return renderer.bytes.data() + MorphReleaseRva + MorphBranchOffset;
}

} // namespace GD3D11ExitFix
