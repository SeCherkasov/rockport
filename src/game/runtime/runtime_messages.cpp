#include "game/runtime/diagnostics/diagnostic_report.h"
#include "platform/imports.h"
#include "game/runtime/runtime_messages.h"
#include "game/runtime/message_dialog.h"
#include "game/string/byte_string.h"
#include "game/string/line_endings.h"
#include "platform/files.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/copy.h"
#include "game/runtime/original_data/objects.h"
#include "game/lua/original_data/objects.h"
#include "game/net/original_data/objects.h"
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) RuntimeMessageArguments { int number; };
// Relative to native EBP-124h. Only witnessed fields are named; the module-name
// buffer and written-count pointer are exposed to the existing host callbacks.
struct __attribute__((may_alias)) RuntimeMessageFrame {
    char* allocationBase;
    char program[0x105];
    unsigned char unk_109[7];
    unsigned cookie;
    char* programName;
    char* output;
    unsigned written;
    unsigned index;
};
static_assert(sizeof(RuntimeMessageArguments) == 4);
static_assert(sizeof(RuntimeMessageFrame) == 0x124);
static_assert(offsetof(RuntimeMessageFrame, program) == 4);
static_assert(offsetof(RuntimeMessageFrame, cookie) == 0x110);
static_assert(offsetof(RuntimeMessageFrame, programName) == 0x114);
static_assert(offsetof(RuntimeMessageFrame, output) == 0x118);
static_assert(offsetof(RuntimeMessageFrame, written) == 0x11c);
static_assert(offsetof(RuntimeMessageFrame, index) == 0x120);
namespace {
struct __attribute__((may_alias)) RuntimeMessageRow {
    int code;
    const void* text;
};
static_assert(sizeof(RuntimeMessageRow) == 8);
static_assert(offsetof(RuntimeMessageRow, text) == 4);

constexpr unsigned kMessageCount = 19;

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
NFS_COPY_REF(rdata_008B8D88);
NFS_COPY_REF(rdata_008B8D98);
NFS_COPY_REF(rdata_008B8DA8);
NFS_COPY_REF(rdata_008B8DB8);
NFS_COPY_REF(rdata_008B8DC8);
NFS_COPY_REF(rdata_008B8E6C);
NFS_COPY_REF(rdata_008B8E94);
NFS_COPY_REF(rdata_008B8ECC);
NFS_COPY_REF(rdata_008B8F04);
NFS_COPY_REF(rdata_008B8F2C);
NFS_COPY_REF(rdata_008B8F64);
NFS_COPY_REF(rdata_008B8F90);
NFS_COPY_REF(rdata_008B8FB4);
NFS_COPY_REF(rdata_008B8FE4);
NFS_COPY_REF(rdata_008B9010);
NFS_COPY_REF(rdata_008B90A8);
NFS_COPY_REF(rdata_008B90D4);
NFS_COPY_REF(rdata_008B9100);

constinit const RuntimeMessageRow kRuntimeMessages[] = {
    {0x02, rdata_008B9100_ref}, {0x08, rdata_008B90D4_ref},
    {0x09, rdata_008B90A8_ref}, {0x0a, rdata_008B9010_ref},
    {0x10, rdata_008B8FE4_ref}, {0x11, rdata_008B8FB4_ref},
    {0x12, rdata_008B8F90_ref}, {0x13, rdata_008B8F64_ref},
    {0x18, rdata_008B8F2C_ref}, {0x19, rdata_008B8F04_ref},
    {0x1a, rdata_008B8ECC_ref}, {0x1b, rdata_008B8E94_ref},
    {0x1c, rdata_008B8E6C_ref}, {0x1d, rdata_008B8DC8_ref},
    {0x78, rdata_008B8DB8_ref}, {0x79, rdata_008B8DA8_ref},
    {0x7a, rdata_008B8D98_ref}, {0xfc, str::bytes::carriageReturnLineFeed},
    {0xff, rdata_008B8D88_ref},
    // Exhausted searches used to read the two words after the message rows.
    {0, nullptr}
};
static_assert(sizeof(kRuntimeMessages) == (kMessageCount + 1) * sizeof(RuntimeMessageRow));
#endif

using BannerAction = void();
using StandardHandle = void* NFS_STDCALL(int);
using ModuleName = unsigned NFS_STDCALL(void*, char*, unsigned);
volatile int& ErrorMode() {
    return *reinterpret_cast<volatile int*>(NFS_AT(bss_009BA9EC));
}
volatile int& ApplicationType() {
    return *reinterpret_cast<volatile int*>(NFS_AT(data_00906230));
}
BannerAction* volatile& BannerHook() {
    return *reinterpret_cast<BannerAction* volatile*>(NFS_AT(bss_009BAC14));
}
bool ConsoleRequested() {
    return ErrorMode() == 1 || (ErrorMode() == 0 && ApplicationType() == 1);
}
const volatile RuntimeMessageRow& Row(unsigned index) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    // The original final lookup may read into its live formatter slots.
    const unsigned base = reinterpret_cast<unsigned>(OpaqueAt(0x00906838u));
    return *reinterpret_cast<const volatile RuntimeMessageRow*>(base + index * 8u);
#else
    return kRuntimeMessages[index];
#endif
}
const char* Text(unsigned index) { return static_cast<const char*>(Row(index).text); }
char* Advance(char* p, unsigned count) {
    return reinterpret_cast<char*>(reinterpret_cast<unsigned>(p) + count);
}
char* Program(volatile RuntimeMessageFrame& f) {
    return const_cast<char*>(f.program);
}
void ReportDebug(unsigned index) {
    const char* const text = Text(index);
    if (::nfs::runtime::DiagnosticReport::Report(1, nullptr, 0, nullptr, text) == 1)
        asm volatile("int3");
}
void WriteConsole(volatile RuntimeMessageFrame& f) {
    const unsigned size = str::bytes::Length(Text(f.index));
    // Native captures this second table pointer before GetStdHandle callbacks.
    const char* const text = Text(f.index);
    auto* const query = *reinterpret_cast<StandardHandle* volatile*>(NFS_IMPORT_AT(GetStdHandle));
    void* const handle = query(-12);
    platform::files::Write(handle, text, size,
                          const_cast<unsigned*>(&f.written), nullptr);
}
void PrepareProgramName(volatile RuntimeMessageFrame& f) {
    f.program[0x104] = 0;
    auto* const query = *reinterpret_cast<ModuleName* volatile*>(NFS_IMPORT_AT(GetModuleFileNameA));
    if (query(nullptr, Program(f), 0x104u) == 0)
        str::bytes::Copy(Program(f), reinterpret_cast<const char*>(NFS_AT(rdata_008B9170)));
    f.programName = Program(f);
    if (str::bytes::Length(f.programName) + 1u > 0x3cu) {
        const unsigned length = str::bytes::Length(Program(f));
        f.programName = Advance(f.programName, length - 0x3bu);
        str::bytes::CopyPadded(f.programName,
                             reinterpret_cast<const char*>(NFS_AT(rdata_008A40D8)), 3u);
    }
}
void FillDialog(volatile RuntimeMessageFrame& f) {
    str::bytes::Copy(f.output, reinterpret_cast<const char*>(NFS_AT(rdata_008B9154)));
    const char* const name = f.programName;
    char* const firstOutput = f.output;
    str::bytes::Append(firstOutput, name);
    str::bytes::Append(f.output, reinterpret_cast<const char*>(NFS_AT(rdata_008B9128, 0x28)));
    const char* const text = Text(f.index);
    char* const finalOutput = f.output;
    str::bytes::Append(finalOutput, text);
    RuntimeMessageDialog::Show(f.output,
                              reinterpret_cast<const char*>(NFS_AT(rdata_008B9128)), 0x12010u);
}
}

void RuntimeMessages::Banner() {
    if (!ConsoleRequested()) return;
    Write(0xfc);
    if (BannerHook() != nullptr) BannerHook()();
    Write(0xff);
}

__attribute__((noipa)) void RuntimeMessages::WriteIncoming(
    volatile RuntimeMessageFrame& f, const volatile RuntimeMessageArguments& input) {
    f.index = 0;
    while (f.index < kMessageCount) {
        const unsigned index = f.index;
        const int number = input.number;
        if (number == Row(index).code) break;
        f.index = f.index + 1u;
    }
    const unsigned index = f.index;
    const int number = input.number;
    if (number != Row(index).code) return;
    if (input.number != 0xfc && input.number != 0xff) ReportDebug(f.index);
    if (ConsoleRequested()) {
        WriteConsole(f);
    } else if (input.number != 0xfc) {
        PrepareProgramName(f);
        const unsigned nameSize = str::bytes::Length(f.programName);
        const unsigned textSize = str::bytes::Length(Text(f.index));
        const unsigned bytes = (nameSize + textSize + 0x1cu + 3u) & ~3u;
        f.allocationBase = static_cast<char*>(__builtin_alloca(bytes));
        f.output = f.allocationBase;
        FillDialog(f);
    }
}
} // namespace nfs::runtime
