#include "BindingPolicy.h"
#include <iostream>
#include <stdexcept>
using namespace PartyLight;
void Require(bool value,const char* message) {if(!value) throw std::runtime_error(message);}
int main()
{
    KeyBinding draft;
    BindingCapture capture;
    Require(draft==KeyBinding{0,0},"Fresh installs must not assign a shortcut");
    Require(!MatchesBinding({},0,0) && !MatchesBinding({},66,1),"Disabled binding must never trigger, including code zero");
    Require(MatchesBinding({66,1},66,1) && !MatchesBinding({66,1},66,0),"Existing bindings and exact modifiers remain supported");
    BindingRequests requests;KeyBinding requested{66,1};
    Require(!requests.Take(requested),"No request must be distinct from clearing a binding");
    requests.Submit({0,7});
    Require(requests.Take(requested) && requested==KeyBinding{0,0} && !requests.Take(requested),"An explicit clear must transfer once and normalize modifiers");
    requests.Submit({67,5});Require(requests.Take(requested) && requested==KeyBinding{67,5},"Normal bindings must still transfer");
    Require(capture.Process(67,true,false,7,draft)==CaptureResult::Ignored,"Keys outside capture must not edit bindings");
    for(unsigned key=1;key<=237;++key) for(unsigned modifiers=0;modifiers<8;++modifiers)
        Require(UnpackBinding(PackBinding({key,modifiers}))==KeyBinding{key,modifiers},"Cross-thread binding transfer lost the key or modifier combination");
    capture.Start();
    for(auto key:{42u,54u,29u,157u,56u,184u})
        Require(capture.Process(key,true,false,7,draft)==CaptureResult::Ignored && capture.listening,"Modifiers alone must keep listening");
    Require(capture.Process(67,false,true,7,draft)==CaptureResult::Ignored,"Release cannot assign a binding");
    Require(capture.Process(67,true,false,7,draft)==CaptureResult::Accepted && draft==KeyBinding{67,7},"Capture must preserve Shift+Ctrl+Alt and the real key");
    Require(!capture.listening && capture.Busy(),"Framework hotkey must remain guarded until captured-key release");
    Require(capture.Process(67,true,false,0,draft)==CaptureResult::Ignored && draft==KeyBinding{67,7},"Repeated down must not overwrite the binding");
    Require(capture.Process(68,false,true,0,draft)==CaptureResult::Ignored && capture.Busy(),"Unrelated release cannot end the guard");
    Require(capture.Process(67,false,true,0,draft)==CaptureResult::Released && !capture.Busy(),"Captured key release must restore normal handling");
    capture.Start();
    Require(capture.Process(1,true,false,0,draft)==CaptureResult::Cancelled && draft==KeyBinding{67,7} && !capture.Busy(),"Escape must cancel without changing draft");
    capture.Start();
    Require(capture.Process(0,true,false,0,draft)==CaptureResult::Ignored && capture.Process(255,true,false,0,draft)==CaptureResult::Ignored,"Invalid/mouse/gamepad codes cannot become keyboard bindings");
    capture.Cancel();Require(!capture.Busy(),"Closing or timing out must clear capture/release state");
    std::cout<<"PASS: capture lifecycle, modifier-only input, all binding combinations, cancellation and release gating\n";
}
