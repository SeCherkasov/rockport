#include "game/input/diagnostics/input_diagnostics.h"

#include <bit>
#include <cstdarg>

#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::input {

void Init_7f3a72() { InputDiagnostics::Initialize(); }
void ResetOnce_7f385b() { InputDiagnostics::ResetInitialization(); }

void NFS_REGPARM3 SetGate_7f3611(int selector,
                                [[maybe_unused]] unsigned unusedEdx,
                                unsigned char enabled) {
    InputDiagnostics::SetChannelGate(selector, enabled);
}
int PickByPrefix_7f36f5(const signed char* text) {
    return InputDiagnostics::FindDevice(text);
}
int BestPrefixSlot_7f3732(const char* text) {
    return InputDiagnostics::FindChannel(text);
}

void ApplyDeviceSettingsBody(const char* text) {
    InputDiagnostics::ApplyDeviceSettings(text);
}
void ApplyChannelSettingsBody(const char* text) {
    InputDiagnostics::ApplyChannelSettings(text);
}
NFS_TAKE_EDX_CDECL_R(0, void, ApplyDeviceTokens_7f3767,
                     ([[maybe_unused]] const char* text), ApplyDeviceSettingsBody)
NFS_TAKE_EDX_CDECL_R(0, void, ApplyChannelTokens_7f37e7,
                     ([[maybe_unused]] const char* text), ApplyChannelSettingsBody)

int Enable_7f3952(int index, unsigned char enabled) {
    return std::bit_cast<int>(InputDiagnostics::EnableDeviceRaw(index, enabled));
}
int SetDevice_7f399b(int index, unsigned first, unsigned second) {
    InputDiagnostics::RegisterDeviceFromArguments(index, first, second);
    return 0;
}
int SetChannel_7f39e4(int selector, unsigned char enabled) {
    InputDiagnostics::EnableChannelFromArguments(selector, enabled);
    return 0;
}
int SetChannelWord_7f3a1a(int index, unsigned value) {
    InputDiagnostics::SetChannelName(index, reinterpret_cast<const char*>(value));
    return 0;
}
unsigned char RowFlag_7f3989(unsigned index) {
    return InputDiagnostics::DeviceEnabled(index);
}
unsigned RowWord_7f39d2(unsigned index) {
    return reinterpret_cast<unsigned>(InputDiagnostics::DeviceName(index));
}
unsigned char EntryByte_7f3a0b(unsigned index) {
    return InputDiagnostics::ChannelEnabled(index);
}
unsigned EntryWord_7f3a43(unsigned index) {
    return reinterpret_cast<unsigned>(InputDiagnostics::ChannelName(index));
}
int CallRow_7f3a52(unsigned index, unsigned first, unsigned second) {
    return std::bit_cast<int>(InputDiagnostics::InvokeDeviceRaw(index, first, second));
}

}  // namespace nfs::input

namespace nfs::sweep53 {
void Broadcast_7f3863(int channel, const char* format, void* arguments) {
    input::InputDiagnostics::Broadcast(channel, format, arguments);
}
}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f3611, nfs::input::SetGate_7f3611);
NFS_DIAGNOSTIC_CODE(0x007f3611, nfs::input::SetGate_7f3611);
NFS_BIND_CODE(0x007f36f5, nfs::input::PickByPrefix_7f36f5);
NFS_DIAGNOSTIC_CODE(0x007f36f5, nfs::input::PickByPrefix_7f36f5);
NFS_BIND_CODE(0x007f3732, nfs::input::BestPrefixSlot_7f3732);
NFS_DIAGNOSTIC_CODE(0x007f3732, nfs::input::BestPrefixSlot_7f3732);
NFS_BIND_CODE(0x007f3767, nfs::input::ApplyDeviceTokens_7f3767);
NFS_DIAGNOSTIC_CODE(0x007f3767, nfs::input::ApplyDeviceTokens_7f3767);
NFS_BIND_CODE(0x007f37e7, nfs::input::ApplyChannelTokens_7f37e7);
NFS_DIAGNOSTIC_CODE(0x007f37e7, nfs::input::ApplyChannelTokens_7f37e7);
NFS_BIND_CODE(0x007f385b, nfs::input::ResetOnce_7f385b);
NFS_DIAGNOSTIC_CODE(0x007f385b, nfs::input::ResetOnce_7f385b);
NFS_BIND_CODE(0x007f3863, nfs::sweep53::Broadcast_7f3863);
NFS_DIAGNOSTIC_CODE(0x007f3863, nfs::sweep53::Broadcast_7f3863);
NFS_BIND_CODE(0x007f3952, nfs::input::Enable_7f3952);
NFS_DIAGNOSTIC_CODE(0x007f3952, nfs::input::Enable_7f3952);
NFS_BIND_CODE(0x007f3989, nfs::input::RowFlag_7f3989);
NFS_DIAGNOSTIC_CODE(0x007f3989, nfs::input::RowFlag_7f3989);
NFS_BIND_CODE(0x007f399b, nfs::input::SetDevice_7f399b);
NFS_DIAGNOSTIC_CODE(0x007f399b, nfs::input::SetDevice_7f399b);
NFS_BIND_CODE(0x007f39d2, nfs::input::RowWord_7f39d2);
NFS_DIAGNOSTIC_CODE(0x007f39d2, nfs::input::RowWord_7f39d2);
NFS_BIND_CODE(0x007f39e4, nfs::input::SetChannel_7f39e4);
NFS_DIAGNOSTIC_CODE(0x007f39e4, nfs::input::SetChannel_7f39e4);
NFS_BIND_CODE(0x007f3a0b, nfs::input::EntryByte_7f3a0b);
NFS_DIAGNOSTIC_CODE(0x007f3a0b, nfs::input::EntryByte_7f3a0b);
NFS_BIND_CODE(0x007f3a1a, nfs::input::SetChannelWord_7f3a1a);
NFS_DIAGNOSTIC_CODE(0x007f3a1a, nfs::input::SetChannelWord_7f3a1a);
NFS_BIND_CODE(0x007f3a43, nfs::input::EntryWord_7f3a43);
NFS_DIAGNOSTIC_CODE(0x007f3a43, nfs::input::EntryWord_7f3a43);
NFS_BIND_CODE(0x007f3a52, nfs::input::CallRow_7f3a52);
NFS_DIAGNOSTIC_CODE(0x007f3a52, nfs::input::CallRow_7f3a52);
NFS_BIND_CODE(0x007f3a72, nfs::input::Init_7f3a72);
NFS_DIAGNOSTIC_CODE(0x007f3a72, nfs::input::Init_7f3a72);

namespace nfs::sweep12 {

void DebugLogLine_ca3d0(const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    ::nfs::input::InputDiagnostics::WriteDebugLineArguments(format, arguments);
    va_end(arguments);
}

}  // namespace nfs::sweep12

NFS_BIND_CODE(0x006ca3d0, nfs::sweep12::DebugLogLine_ca3d0);
NFS_DIAGNOSTIC_CODE(0x006ca3d0, nfs::sweep12::DebugLogLine_ca3d0);
