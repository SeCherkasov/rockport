#include "game/input/diagnostics/input_diagnostics.h"
#include "game/input/diagnostics/configuration_text.h"

#include "game/runtime/environment.h"

namespace nfs::input {

namespace {
struct alignas(4) DeviceSeparators {
    unsigned short firstTwo;
    char terminator;
    char padding;
};
static_assert(offsetof(DeviceSeparators, terminator) == 2);
static_assert(sizeof(DeviceSeparators) == 4);

constexpr DeviceSeparators kDeviceSeparators{0x2c20u, '\0', '\0'};
constexpr char kDeviceSettingName[] = "PRINT_DEVICE";
constexpr char kChannelSettingName[] = "PRINT_CHANNEL";

const volatile DeviceSeparators& DeviceSettingSeparators() {
    return kDeviceSeparators;
}

const char* DeviceSetting() {
    return runtime::Environment::Read(kDeviceSettingName);
}

const char* ChannelSetting() {
    return runtime::Environment::Read(kChannelSettingName);
}
}  // namespace

void InputDiagnostics::RegisterDeviceFromArguments(
    int index, const unsigned& nameArgument, const unsigned& callbackArgument) {
    const unsigned name = static_cast<const volatile unsigned&>(nameArgument);
    Device(static_cast<unsigned>(index))->name = reinterpret_cast<const char*>(name);
    const unsigned callback = static_cast<const volatile unsigned&>(callbackArgument);
    Device(static_cast<unsigned>(index))->callback =
        reinterpret_cast<DiagnosticPrintCallback*>(callback);
    const char* const setting = DeviceSetting();
    if (setting != nullptr) {
        ApplyDeviceSettings(setting);
    }
}

void InputDiagnostics::RegisterDevice(int index, const char* name,
                                      DiagnosticPrintCallback* callback) {
    const unsigned nameWord = reinterpret_cast<unsigned>(name);
    const unsigned callbackWord = reinterpret_cast<unsigned>(callback);
    RegisterDeviceFromArguments(index, nameWord, callbackWord);
}

unsigned InputDiagnostics::EnableDeviceRaw(int index,
                                          const unsigned char& enabledArgument) {
    if (Device(static_cast<unsigned>(index))->callback == nullptr) {
        return static_cast<unsigned>(index) * 0x0cu;
    }
    const unsigned char enabled =
        static_cast<const volatile unsigned char&>(enabledArgument);
    Device(static_cast<unsigned>(index))->enabled = enabled;
    const char* const setting = DeviceSetting();
    if (setting != nullptr) {
        ApplyDeviceSettings(setting);
    }
    // The native token loop exits with the null token in EAX.
    return 0u;
}

void InputDiagnostics::EnableDevice(int index, unsigned char enabled) {
    EnableDeviceRaw(index, enabled);
}

void InputDiagnostics::SetChannelName(int index, const char* name) {
    Channel(static_cast<unsigned>(index))->name = name;
    const char* const setting = ChannelSetting();
    if (setting != nullptr) {
        ApplyChannelSettings(setting);
    }
}

void InputDiagnostics::EnableChannelFromArguments(
    const int& selectorArgument, const unsigned char& enabledArgument) {
    const unsigned char enabled =
        static_cast<const volatile unsigned char&>(enabledArgument);
    const int selector = static_cast<const volatile int&>(selectorArgument);
    SetChannelGate(selector, enabled);
    const char* const setting = ChannelSetting();
    if (setting != nullptr) {
        ApplyChannelSettings(setting);
    }
}

void InputDiagnostics::EnableChannel(int selector, unsigned char enabled) {
    EnableChannelFromArguments(selector, enabled);
}

void InputDiagnostics::ApplyDeviceSettings(const char* text) {
    char separators[4];
    char buffer[0x100];
    const volatile DeviceSeparators& source = DeviceSettingSeparators();
    const unsigned short word = source.firstTwo;
    __builtin_memcpy(separators, &word, 2u);
    separators[2] = source.terminator;
    ConfigurationText::CopyLower(text, buffer, 0x100u);
    for (char* token = ConfigurationText::NextToken(buffer, separators); token != nullptr;
         token = ConfigurationText::NextToken(nullptr, separators)) {
        if (*token == '-') {
            const signed char* const name =
                reinterpret_cast<const signed char*>(token + 1);
            const int index = FindDevice(name);
            if (index >= 0) {
                Device(static_cast<unsigned>(index))->enabled = 0u;
            }
        } else {
            const signed char* const name = reinterpret_cast<const signed char*>(token);
            const int index = FindDevice(name);
            if (index >= 0) {
                Device(static_cast<unsigned>(index))->enabled = 1u;
            }
        }
    }
}

void InputDiagnostics::ApplyChannelSettings(const char* text) {
    const unsigned separators = 0x003b2c20u;
    char buffer[0x100];
    ConfigurationText::CopyLower(text, buffer, 0x100u);
    for (char* token = ConfigurationText::NextToken(
             buffer, reinterpret_cast<const char*>(&separators));
         token != nullptr;
         token = ConfigurationText::NextToken(nullptr, reinterpret_cast<const char*>(&separators))) {
        const char first = *token;
        if (first == '-' || first == '!') {
            const char* const name = token + 1;
            const int index = FindChannel(name);
            if (index >= 0) {
                SetChannelGate(index, 0u);
            }
        } else {
            const char* const name = token;
            const int index = FindChannel(name);
            if (index >= 0) {
                SetChannelGate(index, 1u);
            }
        }
    }
}

}  // namespace nfs::input
