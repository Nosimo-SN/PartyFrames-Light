#pragma once
#include <cstdint>
#include <atomic>

namespace PartyLight {
struct KeyBinding {
    std::uint32_t key{},modifiers{};
    bool operator==(const KeyBinding&) const = default;
};
constexpr bool ModifierKey(std::uint32_t key) noexcept
{
    return key==42 || key==54 || key==29 || key==157 || key==56 || key==184;
}
constexpr std::uint32_t PackBinding(KeyBinding binding) noexcept { return binding.key ? binding.key | ((binding.modifiers&7u)<<8) : 0; }
constexpr KeyBinding UnpackBinding(std::uint32_t value) noexcept { return {value&255u,(value>>8)&7u}; }
constexpr bool MatchesBinding(KeyBinding binding,std::uint32_t key,std::uint32_t modifiers) noexcept
{
    return binding.key!=0 && binding.key==key && binding.modifiers==modifiers;
}
class BindingRequests {
public:
    void Submit(KeyBinding binding) noexcept {pending=PackBinding(binding);}
    bool Take(KeyBinding& binding) noexcept {
        const auto value=pending.exchange(noRequest);
        if(value==noRequest) return false;
        binding=UnpackBinding(value);return true;
    }
private:
    static constexpr std::uint32_t noRequest=0xFFFFFFFFu;
    std::atomic_uint pending{noRequest};
};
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
