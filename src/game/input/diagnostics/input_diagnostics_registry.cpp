#include "game/input/diagnostics/input_diagnostics.h"
#include "game/input/diagnostics/configuration_text.h"

namespace nfs::input {

namespace {
constexpr char kAll[] = "print_ch_all";
constexpr char kReal[] = "print_ch_real";
constexpr char kAlert[] = "print_ch_alert";
constexpr char kDebug[] = "print_ch_debug";
constexpr char kStd[] = "print_ch_std";
constexpr char kSystem[] = "print_ch_system";
constexpr char kCodec[] = "print_ch_codec";
constexpr char kMath[] = "print_ch_math";
constexpr char kMemory[] = "print_ch_memory";
constexpr char kFile[] = "print_ch_file";
constexpr char kStream[] = "print_ch_stream";
constexpr char kInput[] = "print_ch_input";
constexpr char kEaglCore[] = "print_ch_eaglcore";
constexpr char kEaglAnim[] = "print_ch_eaglanim";
constexpr char kEaglRender[] = "print_ch_eaglrend";
constexpr char kConsole[] = "print_dev_console";
constexpr char kDebugger[] = "print_dev_debugger";

// Keep the physical callback targets: the raw dispatcher also reads EAX.
extern DiagnosticPrintCallback printConsole __asm__("nfs_code_8338148");
extern DiagnosticPrintCallback printDebugger __asm__("nfs_code_8338168");

struct DiagnosticRegistry {
    DiagnosticChannelRow channels[64];
    DiagnosticDeviceRow devices[8];
};
static_assert(offsetof(DiagnosticRegistry, devices) == 0x200);
static_assert(sizeof(DiagnosticRegistry) == 0x260);

constinit DiagnosticRegistry registry{
    .channels = {
        {kAll, 0, 1, {}},
        {kReal, 0, 1, {}},
        {kAlert, 1, 1, {}},
        {kDebug, 0, 1, {}},
        {kStd, 0, 1, {}},
        {kSystem, 0, 1, {}},
        {kCodec, 0, 1, {}},
        {kMath, 0, 1, {}},
        {kMemory, 0, 1, {}},
        {kFile, 0, 1, {}},
        {kStream, 0, 1, {}},
        {kInput, 0, 1, {}},
        {kEaglCore, 0, 1, {}},
        {kEaglAnim, 0, 1, {}},
        {kEaglRender, 0, 1, {}},
    },
    .devices = {
        {kConsole, printConsole, 1, {}},
        {kDebugger, printDebugger, 1, {}},
    },
};

unsigned char volatile& Initialized() {
    static constinit volatile unsigned char initialized = 0;
    return initialized;
}
}  // namespace

volatile DiagnosticDeviceRow* InputDiagnostics::Device(unsigned index) {
    // The raw entry points use unchecked 32-bit index arithmetic.
    const unsigned base = reinterpret_cast<unsigned>(registry.devices);
    return reinterpret_cast<volatile DiagnosticDeviceRow*>(base + index * 0x0cu);
}

volatile DiagnosticChannelRow* InputDiagnostics::Channel(unsigned index) {
    const unsigned base = reinterpret_cast<unsigned>(registry.channels);
    return reinterpret_cast<volatile DiagnosticChannelRow*>(base + index * 8u);
}

void InputDiagnostics::Initialize() {
    if (Initialized() != 0u) {
        return;
    }
    Initialized() = 1u;
    for (unsigned index = 0; index != 8u; ++index) {
        Device(index)->enabled = 0u;
    }
    for (unsigned index = 0; index != 64u; ++index) {
        Channel(index)->enabled = 0u;
    }
    for (unsigned index = 6u; index != 8u; ++index) {
        Device(index)->name = nullptr;
        Device(index)->callback = nullptr;
    }
    for (unsigned index = 32u; index != 64u; ++index) {
        Channel(index)->name = nullptr;
        Channel(index)->selected = 0u;
    }
    EnableChannel(2, 1u);
    EnableDevice(0, 1u);
}

void InputDiagnostics::ResetInitialization() {
    Initialized() = 0u;
}

const char* InputDiagnostics::DeviceName(unsigned index) {
    return Device(index)->name;
}

unsigned char InputDiagnostics::DeviceEnabled(unsigned index) {
    return Device(index)->enabled;
}

const char* InputDiagnostics::ChannelName(unsigned index) {
    return Channel(index)->name;
}

unsigned char InputDiagnostics::ChannelEnabled(unsigned index) {
    return Channel(index)->enabled;
}

void InputDiagnostics::SetChannelGate(int selector, unsigned char enabled) {
    if (selector == 0) {
        for (unsigned index = 0; index != 64u; ++index) {
            Channel(index)->enabled = enabled;
        }
    } else if (selector == 1) {
        for (unsigned index = 0; index != 64u; ++index) {
            if (Channel(index)->selected != 0u) {
                Channel(index)->enabled = enabled;
            }
        }
    } else {
        Channel(static_cast<unsigned>(selector))->enabled = enabled;
    }
}

int InputDiagnostics::FindDevice(const signed char* const& argument) {
    int best = -1;
    int longest = 0;
    for (unsigned index = 0; index != 8u; ++index) {
        const char* const name = Device(index)->name;
        if (name != nullptr) {
            const signed char* const text =
                static_cast<const signed char* const volatile&>(argument);
            const int length = ConfigurationText::CommonPrefix(
                reinterpret_cast<const signed char*>(name), text);
            if (length > longest) {
                best = static_cast<int>(index);
                longest = length;
            }
        }
    }
    return best;
}

int InputDiagnostics::FindChannel(const char* const& argument) {
    int best = -1;
    int longest = 0;
    for (unsigned index = 0; index != 64u; ++index) {
        const char* const name = Channel(index)->name;
        if (name != nullptr) {
            const char* const text = static_cast<const char* const volatile&>(argument);
            const int length = ConfigurationText::CommonPrefix(
                reinterpret_cast<const signed char*>(name),
                reinterpret_cast<const signed char*>(text));
            if (length > longest) {
                best = static_cast<int>(index);
                longest = length;
            }
        }
    }
    return best;
}

unsigned InputDiagnostics::InvokeDeviceRaw(unsigned index, const unsigned& first,
                                           const unsigned& second) {
    DiagnosticPrintCallback* const callback = Device(index)->callback;
    if (callback == nullptr) {
        return 0u;
    }
    const unsigned secondWord = static_cast<const volatile unsigned&>(second);
    const unsigned firstWord = static_cast<const volatile unsigned&>(first);
    using RawCallback = unsigned(unsigned, unsigned);
    return reinterpret_cast<RawCallback*>(callback)(firstWord, secondWord);
}

}  // namespace nfs::input
