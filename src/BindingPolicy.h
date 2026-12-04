#pragma once
#include <cstdint>

namespace PartyLight {
struct KeyBinding {
    std::uint32_t key{66},modifiers{1};
    bool operator==(const KeyBinding&) const = default;
};
constexpr bool ModifierKey(std::uint32_t key) noexcept
{
    return key==42 || key==54 || key==29 || key==157 || key==56 || key==184;
}
constexpr std::uint32_t PackBinding(KeyBinding binding) noexcept { return binding.key | ((binding.modifiers&7u)<<8); }
constexpr KeyBinding UnpackBinding(std::uint32_t value) noexcept { return {value&255u,(value>>8)&7u}; }
enum class CaptureResult {Ignored, Accepted, Cancelled, Released};
struct BindingCapture {
    bool listening{};
    std::uint32_t releaseKey{};
    void Start() noexcept { listening=true;releaseKey=0; }
    void Cancel() noexcept { listening=false;releaseKey=0; }
    bool Busy() const noexcept { return listening || releaseKey!=0; }
    CaptureResult Process(std::uint32_t key,bool down,bool up,std::uint32_t modifiers,KeyBinding& draft) noexcept
    {
        if(releaseKey && key==releaseKey) {
            if(up) {releaseKey=0;return CaptureResult::Released;}
            return CaptureResult::Ignored;
        }
        if(!listening || !down || ModifierKey(key) || key==0 || key>237) return CaptureResult::Ignored;
        if(key==1) {Cancel();return CaptureResult::Cancelled;}
        draft={key,modifiers&7u};listening=false;releaseKey=key;
        return CaptureResult::Accepted;
    }
};
}
