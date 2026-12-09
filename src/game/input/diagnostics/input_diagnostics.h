#pragma once

#include <cstddef>

namespace nfs::input {

using DiagnosticPrintCallback = void(int channel, const char* line);

struct __attribute__((may_alias)) DiagnosticDeviceRow {
    const char* name;
    DiagnosticPrintCallback* callback;
    unsigned char enabled;
    unsigned char unk_09[3];
};
static_assert(sizeof(DiagnosticDeviceRow) == 0x0c);
static_assert(offsetof(DiagnosticDeviceRow, callback) == 4);
static_assert(offsetof(DiagnosticDeviceRow, enabled) == 8);

struct __attribute__((may_alias)) DiagnosticChannelRow {
    const char* name;
    unsigned char enabled;
    unsigned char selected;
    unsigned char unk_06[2];
};
static_assert(sizeof(DiagnosticChannelRow) == 8);
static_assert(offsetof(DiagnosticChannelRow, enabled) == 4);
static_assert(offsetof(DiagnosticChannelRow, selected) == 5);

int Enable_7f3952(int index, unsigned char enabled);
int SetDevice_7f399b(int index, unsigned first, unsigned second);
int CallRow_7f3a52(unsigned index, unsigned first, unsigned second);
int SetChannel_7f39e4(int selector, unsigned char enabled);

// Owns the device and channel rows and their initialization state.
// Callback implementations, string parsing and formatting remain external.
class InputDiagnostics {
public:
    static void WriteDebugLine(const char* format, ...);
    static void WriteDebugLineArguments(const char* format, void* arguments);

    static void Initialize();
    static void ResetInitialization();
    static void RegisterDevice(int index, const char* name,
                               DiagnosticPrintCallback* callback);
    static void EnableDevice(int index, unsigned char enabled);
    static const char* DeviceName(unsigned index);
    static unsigned char DeviceEnabled(unsigned index);
    static int FindDevice(const signed char* const& text);
    static void SetChannelName(int index, const char* name);
    static void EnableChannel(int selector, unsigned char enabled);
    static void SetChannelGate(int selector, unsigned char enabled);
    static const char* ChannelName(unsigned index);
    static unsigned char ChannelEnabled(unsigned index);
    static int FindChannel(const char* const& text);
    static void ApplyDeviceSettings(const char* text);
    static void ApplyChannelSettings(const char* text);
    static void Broadcast(int channel, const char* format, void* arguments);
    static void BroadcastWide(int channel, const void* format, void* arguments);

private:
    static volatile DiagnosticDeviceRow* Device(unsigned index);
    static volatile DiagnosticChannelRow* Channel(unsigned index);
    static unsigned EnableDeviceRaw(int index, const unsigned char& enabled);
    static void RegisterDeviceFromArguments(int index, const unsigned& name,
                                           const unsigned& callback);
    static void EnableChannelFromArguments(const int& selector,
                                           const unsigned char& enabled);
    static unsigned InvokeDeviceRaw(unsigned index, const unsigned& first,
                                    const unsigned& second);

    friend int Enable_7f3952(int, unsigned char);
    friend int SetDevice_7f399b(int, unsigned, unsigned);
    friend int CallRow_7f3a52(unsigned, unsigned, unsigned);
    friend int SetChannel_7f39e4(int, unsigned char);
};

}  // namespace nfs::input
