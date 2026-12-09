#pragma once

namespace nfs::input::controller {
bool LastInputWasPad();
bool MousePointerEnabled();
void NoteGamepadActivity();
bool ConsumeQuitRequest();
void ProcessDeviceState(unsigned size, void* state, bool success, bool signedAxes = false);
unsigned FrontendButton(unsigned address, unsigned physical);
void DescribeBinding(char* text);
unsigned StartPrompt(unsigned original);
}  // namespace nfs::input::controller
