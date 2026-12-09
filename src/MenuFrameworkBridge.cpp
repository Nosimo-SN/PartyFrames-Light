#include "MenuFrameworkBridge.h"
#include "SKSEMenuFramework.h"
#include <mutex>

namespace PartyLight {
namespace {
namespace MF=SKSEMenuFramework;
namespace Gui=ImGuiMCP;
std::mutex mutex;
KeyBinding active,draft;
BindingCapture capture;
std::atomic_bool available{},editorRequested{};
BindingRequests bindingRequested;
bool hotkeyGuard{},previousHotkey{},saving{};
std::chrono::steady_clock::time_point captureDeadline;
std::string status="Changes apply only when you click Save binding.";

bool MenuOpen() { auto* main=MF::GetMainWindow();return main && main->IsOpen.load(); }
void RestoreHotkey()
{
    if(hotkeyGuard) {MF::SetHotkeyEnabled(previousHotkey);hotkeyGuard=false;}
}
void CancelCapture()
{
    capture.Cancel();RestoreHotkey();
}
std::string KeyName(unsigned code)
{
    if(!code) return "Not set";
    wchar_t name[128]{};
    const LONG scan=static_cast<LONG>(((code&127u)<<16) | (code>=128?1u<<24:0));
    if(!GetKeyNameTextW(scan,name,128)) return std::format("Scan code {}",code);
    char text[512]{};
    WideCharToMultiByte(CP_UTF8,0,name,-1,text,512,nullptr,nullptr);
    return text;
}
std::string BindingName(KeyBinding binding)
{
    if(!binding.key) return "Not set";
    std::string name;
    if(binding.modifiers&1) name+="Shift + ";
    if(binding.modifiers&2) name+="Ctrl + ";
    if(binding.modifiers&4) name+="Alt + ";
    return name+KeyName(binding.key);
}
void __stdcall Render()
{
    std::scoped_lock lock(mutex);
    Gui::Text("PartyFrames Light - shortcut recovery");
    Gui::TextWrapped("Current binding: %s",BindingName(active).c_str());
    Gui::TextWrapped("Draft binding: %s",BindingName(draft).c_str());
    Gui::TextWrapped("Reach this page through SKSE Menu Framework even if PartyFrames' own shortcut is intercepted. Save here, or launch the Magelight layout editor below.");
    Gui::BeginDisabled(saving);
    if(capture.listening) {
        Gui::TextWrapped("Hold any Shift/Ctrl/Alt modifiers, then press a key. Escape cancels. Capture times out after 30 seconds.");
        if(Gui::Button("Cancel capture")) {CancelCapture();status="Capture cancelled.";}
    } else if(capture.releaseKey) {
        Gui::TextWrapped("Release the captured key before saving.");
    } else if(Gui::Button("Change binding (press a key)")) {
        previousHotkey=MF::IsHotkeyEnabled();MF::SetHotkeyEnabled(false);hotkeyGuard=true;
        capture.Start();captureDeadline=std::chrono::steady_clock::now()+30s;
        status="Waiting for a key. Other mods or system shortcuts may still intercept it.";
    }
    Gui::BeginDisabled(capture.Busy());
    if(Gui::BeginCombo("Key (mouse fallback)",KeyName(draft.key).c_str())) {
        if(Gui::Selectable("Not set",draft.key==0)) draft={};
        // Explicit known DirectInput keys; never infer bindings from virtual-key numbers.
        constexpr unsigned keys[]{59,60,61,62,63,64,65,66,67,68,87,88,199,207,210,211,197,200,208,203,205,201,209,
            30,48,46,32,18,33,34,35,23,36,37,38,50,49,24,25,16,19,31,20,22,47,17,45,21,44,
            2,3,4,5,6,7,8,9,10,11,12,13,14,15,26,27,28,39,40,41,43,51,52,53,55,57,58,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,156,181};
        for(auto key:keys) if(Gui::Selectable(KeyName(key).c_str(),draft.key==key)) draft.key=key;
        Gui::EndCombo();
    }
    for(auto [label,mask]:{std::pair{"Require Shift",1u},{"Require Ctrl",2u},{"Require Alt",4u}}) {
        bool checked=(draft.modifiers&mask)!=0;
        Gui::BeginDisabled(!draft.key);
        if(Gui::Checkbox(label,&checked)) draft.modifiers=checked?(draft.modifiers|mask):(draft.modifiers&~mask);
        Gui::EndDisabled();
    }
    if(Gui::Button("Save binding")) {
        saving=true;bindingRequested.Submit(draft);status="Saving binding...";
    }
    Gui::SameLine();
    if(Gui::Button("Discard changes")) {draft=active;status="Unsaved changes discarded.";}
    if(Gui::Button("Clear binding / restore default")) {draft={};status="Not set selected. Click Save binding to apply.";}
    Gui::EndDisabled();
    if(Gui::Button("Open PartyFrames layout editor")) {
        CancelCapture();draft=active;status="Opening the layout editor after this menu closes.";
        if(auto* main=MF::GetMainWindow()) main->IsOpen=false;
        editorRequested=true;
    }
    Gui::EndDisabled();
    Gui::TextWrapped("%s",status.c_str());
    Gui::TextWrapped("Closing this menu discards unsaved edits. If capture cannot receive a key, choose it with the mouse fallback. System overlays and other mods may still react to a captured chord; this page does not detect every conflict.");
}
bool __stdcall Input(RE::InputEvent* event)
{
    if(!available || !event || !MenuOpen() || event->GetDevice()!=RE::INPUT_DEVICE::kKeyboard) return false;
    auto* button=event->AsButtonEvent();if(!button) return false;
    std::scoped_lock lock(mutex);
    const auto code=button->GetIDCode();
    const bool heldCaptured=capture.releaseKey && code==capture.releaseKey;
    const unsigned modifiers=(GetAsyncKeyState(VK_SHIFT)&0x8000?1u:0u)|(GetAsyncKeyState(VK_CONTROL)&0x8000?2u:0u)|(GetAsyncKeyState(VK_MENU)&0x8000?4u:0u);
    const auto result=capture.Process(code,button->IsDown(),!button->IsPressed(),modifiers,draft);
    if(result==CaptureResult::Accepted) status="Captured "+BindingName(draft)+". Release the key, then Save binding.";
    if(result==CaptureResult::Cancelled) status="Capture cancelled.";
    if(result==CaptureResult::Cancelled || result==CaptureResult::Released) RestoreHotkey();
    return heldCaptured || result!=CaptureResult::Ignored;
}
void __stdcall Event(MF::Model::EventType event)
{
    if(event!=MF::Model::kCloseMenu) return;
    std::scoped_lock lock(mutex);CancelCapture();draft=active;
}
}
void InitializeFrameworkMenu()
{
    auto module=GetModuleHandleW(L"SKSEMenuFramework.dll");
    if(!module) {SKSE::log::info("Optional SKSE Menu Framework absent; Magelight settings remain available");return;}
    for(const auto* symbol:{"AddSectionItem","GetMainWindow","RegisterInpoutEvent","RegisterEventPriority","SetHotkeyEnabled","IsHotkeyEnabled",
        "igTextV","igTextWrappedV","igButton","igCheckbox","igBeginCombo","igEndCombo","igSelectable_Bool","igSameLine","igBeginDisabled","igEndDisabled"}) {
        if(!GetProcAddress(module,symbol)) {SKSE::log::warn("Menu Framework recovery page unavailable: missing export {}",symbol);return;}
    }
    MF::SetSection("PartyFrames Light");MF::AddSectionItem("Keybinding",Render);
    MF::AddInputEvent(Input);MF::AddEvent(Event,0);
    available=true;
    SKSE::log::info("Optional SKSE Menu Framework page registered: PartyFrames Light / Keybinding");
}
void SyncFrameworkBinding(KeyBinding binding)
{
    std::scoped_lock lock(mutex);
    if(draft==active && !capture.Busy()) draft=binding;
    active=binding;
}
bool FrameworkBlocksShortcut() {return available && (MenuOpen() || MF::IsAnyBlockingWindowOpened());}
bool TakeFrameworkBinding(KeyBinding& binding)
{
    return bindingRequested.Take(binding);
}
bool TakeFrameworkEditorRequest() {return editorRequested.exchange(false);}
void ReportFrameworkSave(bool success)
{
    std::scoped_lock lock(mutex);saving=false;
    status=success?"Binding saved. It is active immediately.":"Binding changed for this session, but writing PartyLight.json failed. Check PartyLight.log.";
}
void PollFrameworkMenu()
{
    if(!available) return;
    std::scoped_lock lock(mutex);
    if(capture.Busy() && (!MenuOpen() || std::chrono::steady_clock::now()>=captureDeadline)) {
        CancelCapture();status="Capture cancelled or timed out.";
    }
}
}
