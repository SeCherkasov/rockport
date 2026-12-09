#pragma once

namespace nfs::platform::input {

// Compatibility services for the existing 32-bit game. Handles and native
// request records are opaque; the backend preserves their binary contracts.
// DirectInput device operations retain native HRESULTs and state records.
int ReadDeviceState(void* device, unsigned size, void* state);
int PollDevice(void* device);
int AcquireDevice(void* device);

short KeyState(int key);
unsigned KeyStateWord(int key);
unsigned MapKeyForLayout(unsigned code, unsigned kind, void* layout);
void* KeyboardLayout(unsigned thread);
unsigned MapKey(unsigned code, unsigned kind);
int KeyText(unsigned key, unsigned scan, const unsigned char* state, wchar_t* text, int size, unsigned flags);
unsigned SendEvents(unsigned count, void* events, int size);

int OpenDriver(void* instance, unsigned version, const void* interfaceId, void** out, void* outer);

// Native DirectInput property, format and effect descriptions are opaque.
// Callback pointers and flag words pass through without normalization.
int CreateDevice(void* driver, const void* guid, void** device, void* outer);
int EnumerateDevices(void* driver, unsigned type, const void* callback, void* context, unsigned flags);
int EnumerateObjects(void* device, const void* callback, void* context, unsigned flags);
int SetDeviceProperty(void* device, const void* property, const void* header);
int SetDeviceDataFormat(void* device, const void* format);
int SetDeviceCooperativeLevel(void* device, void* window, unsigned flags);
int CreateEffect(void* device, const void* guid, const void* parameters, void** effect, void* outer);
int SetEffectParameters(void* effect, const void* parameters, unsigned flags);

unsigned ReleaseDriver(void* driver);
unsigned ReleaseDevice(void* device);
unsigned ReleaseEffect(void* effect);
int UnacquireDevice(void* device);
int SendForceFeedbackCommand(void* device, unsigned command);
int EffectStatus(void* effect, unsigned* status);
int StartEffect(void* effect, unsigned count, unsigned flags);
int StopEffect(void* effect);
int UnloadEffect(void* effect);
int GetDeviceProperty(void* device, const void* property, void* header);
int DeviceInfo(void* device, void* description);
int DeviceCapabilities(void* device, void* caps);
int EnumerateCreatedEffects(void* device, void* callback, void* context, unsigned flags);

}  // namespace nfs::platform::input
