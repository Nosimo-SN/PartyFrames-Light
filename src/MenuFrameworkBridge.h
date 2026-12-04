#pragma once
#include "BindingPolicy.h"

namespace PartyLight {
void InitializeFrameworkMenu();
void SyncFrameworkBinding(KeyBinding binding);
bool FrameworkBlocksShortcut();
bool TakeFrameworkBinding(KeyBinding& binding);
bool TakeFrameworkEditorRequest();
void ReportFrameworkSave(bool success);
void PollFrameworkMenu();
}
