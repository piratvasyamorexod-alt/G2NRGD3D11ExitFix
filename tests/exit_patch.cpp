#include "../src/exit_patch.hpp"

#include <algorithm>
#include <cassert>
#include <vector>

using namespace GD3D11ExitFix;

int main() {
    std::vector<std::uint8_t> game(GameImageSize);
    std::copy(GameExitPrologue.begin(), GameExitPrologue.end(), game.begin() + GameExitRva);
    std::copy(GameQuitCode.begin(), GameQuitCode.end(), game.begin() + GameQuitRva);
    assert(FindGameExit({game, GameTimestamp}) == game.data() + GameExitRva);
    assert(!FindGameExit({game, 0}));
    game[GameQuitRva + 2] = Jump;
    assert(!FindGameExit({game, GameTimestamp}));

    std::vector<std::uint8_t> renderer(RendererImageSize);
    std::copy(MorphReleaseCode.begin(), MorphReleaseCode.end(), renderer.begin() + MorphReleaseRva);
    auto* branch = FindMorphReleaseBranch({renderer, RendererTimestamp});
    assert(branch == renderer.data() + MorphReleaseRva + MorphBranchOffset);
    assert(*branch == JumpIfZero);
    assert(branch[1] == 0x0F);
    assert(!FindMorphReleaseBranch({renderer, RendererTimestamp + 1}));
    assert(!FindMorphReleaseBranch({std::span(renderer).first(RendererImageSize - 1), RendererTimestamp}));
    *branch = Jump;
    assert(!FindMorphReleaseBranch({renderer, RendererTimestamp}));
    *branch = JumpIfZero;
    renderer[MorphReleaseRva + 2] = 0x84;
    assert(!FindMorphReleaseBranch({renderer, RendererTimestamp}));
}
