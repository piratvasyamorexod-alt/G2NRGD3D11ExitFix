#pragma once

#include "exit_patch.hpp"

#include <Windows.h>
#include <intrin.h>

namespace GOTHIC_NAMESPACE {
namespace {

using namespace GD3D11ExitFix;

Image ReadImage(HMODULE module) {
    if (!module) return {};
    auto* base = reinterpret_cast<std::uint8_t*>(module);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    constexpr auto lastHeaderOffset = 0x1000 - static_cast<int>(sizeof(IMAGE_NT_HEADERS32));
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew < static_cast<int>(sizeof(IMAGE_DOS_HEADER))
        || dos->e_lfanew > lastHeaderOffset) return {};
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386
        || nt->FileHeader.SizeOfOptionalHeader < sizeof(IMAGE_OPTIONAL_HEADER32)
        || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC) return {};
    return {{base, nt->OptionalHeader.SizeOfImage}, nt->FileHeader.TimeDateStamp};
}

void SkipLateMorphRelease() {
    auto* branch = FindMorphReleaseBranch(ReadImage(GetModuleHandleW(L"g2a_avx2.dll")));
    if (!branch) return;

    DWORD oldProtection;
    if (!VirtualProtect(branch, 1, PAGE_EXECUTE_READWRITE, &oldProtection)) return;
    *branch = Jump;
    if (!FlushInstructionCache(GetCurrentProcess(), branch, 1)) {
        *branch = JumpIfZero;
        FlushInstructionCache(GetCurrentProcess(), branch, 1);
    }
    DWORD unused;
    VirtualProtect(branch, 1, oldProtection, &unused);
}

void __cdecl FinalExit(int code);
auto exitHook = Union::CreateHook(FindGameExit(ReadImage(GetModuleHandleW(nullptr))),
    &FinalExit, Union::HookType::Hook_Detours);

void __cdecl FinalExit(int code) {
    const auto gameBase = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    // The native Quit path reaches CRT exit after the game's ordinary teardown.
    if (code == 0 && reinterpret_cast<std::uintptr_t>(_ReturnAddress()) == gameBase + GameQuitReturnRva) {
        SkipLateMorphRelease();
    }
    exitHook(code);
}

} // namespace
} // namespace GOTHIC_NAMESPACE
