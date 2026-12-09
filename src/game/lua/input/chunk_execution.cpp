#include "game/lua/values/scalar_text_conversion.h"
#include "game/file/streams/static_streams.h"
#include "game/string/formatting/formatter.h"
#include "game/lua/input/chunk_execution.h"
#include "game/lua/input/chunk_loader.h"
#include "game/lua/state/protected_calls.h"
#include "game/lua/state/protected_invocation.h"
#include "game/lua/state/call_execution.h"
#include "core/original.h"
#include "core/fill.h"
#include "game/lua/original_data/objects.h"

namespace nfs::lua {
namespace {
unsigned Bits(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
template<class T> volatile T& At(void* pointer, unsigned offset) {
    return *reinterpret_cast<volatile T*>(Bits(pointer) + offset);
}
volatile Value& Slot(unsigned pointer) { return *reinterpret_cast<volatile Value*>(pointer); }

// The reader pair is published between the four outgoing loader words.
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
LoadBufferPacket(ValueStack* state, const char* bytes, unsigned length, const char* name) {
    BufferChunkReader source;
    int status;
    asm volatile("mov %[bytes],%%eax\n\tmov %[length],%%ecx\n\t"
        "mov %[name],%%edx\n\tmov %[state],%%esi\n\tlea %[source],%%edi\n\t"
        "push %%edx\n\tmov %%eax,(%%edi)\n\tpush %%edi\n\t"
        "push %[reader]\n\tpush %%esi\n\tmov %%ecx,4(%%edi)\n\t"
        "call %P[load]\n\tadd $16,%%esp"
        : "=a"(status) : [bytes] "m"(bytes), [length] "m"(length),
          [name] "m"(name), [state] "m"(state), [source] "m"(source),
          [reader] "i"(&BufferChunkReader::Take), [load] "i"(&ChunkLoader::Load)
        : "ecx", "edx", "esi", "edi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return status;
}

// The native file/buffer path reads the stack base before pushing the handler;
// Finish reads it with that word pending. Both publish wanted after all five.
// Capture the record address first because realigned GCC frames can use ESP.
struct CallRecord { unsigned function; unsigned wanted; };
static_assert(sizeof(CallRecord) == 8);
int __attribute__((noipa, optimize("no-omit-frame-pointer")))
InvokeLoaded(ValueStack* state, bool baseAfterHandler) {
    CallRecord record;
    int status;
#define INVOKE_PACKET \
    "mov %%eax,(%%ecx)\n\tsub %%edx,%%eax\n\tpush %%eax\n\t" \
    "push %%ecx\n\tpush %[invoke]\n\tpush %%esi\n\t" \
    "movl $-1,4(%%ecx)\n\tcall %P[call]\n\tadd $20,%%esp"
#define INVOKE_OPERANDS \
    : "=a"(status) : [state] "m"(state), [record] "m"(record), \
      [invoke] "i"(&ProtectedInvocation::InvokeStack), [call] "i"(&ProtectedCalls::Call) \
    : "ecx", "edx", "esi", "cc", "memory", \
      "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"
    if (baseAfterHandler) {
        asm volatile("mov %[state],%%esi\n\tlea %[record],%%ecx\n\tmov 8(%%esi),%%eax\n\t"
            "push $0\n\tmov 28(%%esi),%%edx\n\tsub $8,%%eax\n\t"
            INVOKE_PACKET INVOKE_OPERANDS);
    } else {
        asm volatile("mov %[state],%%esi\n\tlea %[record],%%ecx\n\tmov 8(%%esi),%%eax\n\t"
            "mov 28(%%esi),%%edx\n\tsub $8,%%eax\n\tpush $0\n\t"
            INVOKE_PACKET INVOKE_OPERANDS);
    }
#undef INVOKE_OPERANDS
#undef INVOKE_PACKET
    return status;
}

// These two typed edges retain the pending four-word lookup packet without
// exposing a C++ pointer-to-member representation to the ABI kernel.
void __attribute__((noipa)) PushAlertName(ValueStack* state, const char* name) {
    state->PushString(name);
}
void __attribute__((noipa)) FindAlert(ValueStack* state, int index) {
    state->GetTable(index);
}
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
LookupAlert(ValueStack* state) {
    unsigned top;
    asm volatile("mov %[state],%%esi\n\tpush %[name]\n\tpush %%esi\n\t"
        "call %P[push]\n\tpush $-10001\n\tpush %%esi\n\tcall %P[get]\n\t"
        "mov 8(%%esi),%%eax\n\tadd $16,%%esp"
        : "=a"(top) : [state] "m"(state), [name] "i"(&::nfs::copy::raw::rdata_008A4720[0]),
          [push] "i"(&PushAlertName), [get] "i"(&FindAlert)
        : "ecx", "edx", "esi", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return top;
}

int Complete(ValueStack* state, int status, bool baseAfterHandler) {
    if (status == 0) status = InvokeLoaded(state, baseAfterHandler);
    ChunkExecution::Report(state, status);
    return status;
}
int __attribute__((noipa)) ExecuteFileHeld(ValueStack* state, const char* name) {
    return Complete(state, ChunkLoader::LoadFile(state, name), false);
}
int __attribute__((noipa)) ExecuteBufferHeld(
    ValueStack* state, const char* bytes, unsigned length, const char* name) {
    return Complete(state, LoadBufferPacket(state, bytes, length, name), false);
}
}  // namespace

int ChunkExecution::ExecuteFile(ValueStack* state, const char* name) {
    // Callbacks can reach the original entry frame; use a separate held packet.
    return ExecuteFileHeld(state, name);
}
int ChunkExecution::ExecuteBuffer(
    ValueStack* state, const char* bytes, unsigned length, const char* name) {
    return ExecuteBufferHeld(state, bytes, length, name);
}
// 61C700: cdecl2, plain RET; forward the complete ExecuteBuffer status.
// The same borrowed text is both the chunk bytes and its diagnostic name.
int ChunkExecution::ExecuteText(ValueStack* state, const char* text) {
    const unsigned length = ::nfs::TextLength(text);
    return ExecuteBuffer(state, text, length, text);
}
int ChunkExecution::Finish(ValueStack* state, int status) {
    return Complete(state, status, true);
}
void ChunkExecution::Report(ValueStack* state, int status) {
    if (status == 0) return;
    const unsigned top = LookupAlert(state);
    const unsigned alert = top - 8u;
    if (alert != 0 && Slot(alert).kind == 6) {
        const unsigned hole = top - 16u;
        for (unsigned at = top; at > hole; at -= 8u) {
            Slot(at).kind = Slot(at - 8u).kind;
            Slot(at).payload = Slot(at - 8u).payload;
        }
        const unsigned freshTop = At<unsigned>(state, 8);
        Slot(hole).kind = Slot(freshTop).kind;
        Slot(hole).payload = Slot(freshTop).payload;
        CallExecution::Call(state, reinterpret_cast<Value*>(At<unsigned>(state, 8) - 16u), 0);
        return;
    }
    const unsigned message = top - 16u;
    const char* text = nullptr;
    if (message != 0 && (Slot(message).kind == 4 ||
        ScalarTextConversion::ConvertNumber(state, reinterpret_cast<Value*>(message)) != 0)) {
        text = reinterpret_cast<const char*>(Slot(message).payload + 16u);
    }
    ::nfs::str::format::PrintfFormatter::PrintStream(file::StandardErrorStream(),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A4708, 0x14)), text);
    At<unsigned>(state, 8) = At<unsigned>(state, 8) - 16u;
}
}  // namespace nfs::lua
