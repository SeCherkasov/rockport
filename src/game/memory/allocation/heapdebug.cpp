#include "game/script/speedscript.h"

#include <bit>
#include "game/memory/heap/general_heap.h"
#include "game/memory/formatting/game_text_formatter.h"
#include <stdarg.h>

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/pools/slotpool.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "game/memory/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::script {
long double bStrToFloat_461020(const char* text);
}  // namespace nfs::script

// Remaining allocation diagnostics, script parsing and arena operations.
// General heap and pool algorithms live in memory/heap.

namespace nfs::memory {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

struct Sink {
    char*         buffer;
    int           limit;
    unsigned char console;
    unsigned char unused[3];
    int           character;
};

// The game formatter borrows this established sink and the native argument
// cursor. On the 32-bit target va_list already has the cursor representation.
inline int FormatInto(Sink* sink, const char* format, va_list arguments) {
    return GameTextFormatter::Format(sink, format, arguments);
}

// 0x00462830, not restored. An insertion sort over a circular list whose
// sentinel is the object itself; the comparator is cdecl and takes two nodes.

// 0x00461D00: the whole script initialization protocol. The
// third argument is the length the two openers below compute for it.
inline void ScriptOpen(void* self, const void* source, const char* text,
                       unsigned length) {
    ::nfs::script::SpeedScript::Init(
        self, static_cast<const char*>(source), text, std::bit_cast<int>(length));
}

// 0x00461020, the game's own strtof, and an address we have replaced. It
// leaves its answer on the coprocessor stack at full width and reads until the
// first character it cannot use; every caller in the image narrows it with an
// `fstp DWORD PTR`, so the narrowing belongs at the store and not here.
inline long double ToFloat(const char* text) {
    return ::nfs::Named<long double(const char*)>(&::nfs::script::bStrToFloat_461020)(text);
}

}  // namespace

// 0x00463D80. thiscall, `ret 0x4`. Remembers the size at +0x0C and takes the
// block for it from the runtime heap, not from any pool of the game's.
void* NFS_THISCALL Construct_463d80(void* self, unsigned size) {
    At<unsigned>(self, 0xc) = size;
    At<void*>(self, 0x8) = runtime::Allocate(size);
    return self;
}

// 0x00463DB0. thiscall, `ret 0x4`. Puts a node at the end of the circular
// list whose sentinel is at +0x0C: next at +0x00, previous at +0x04, so the
// sentinel's +0x10 is the tail.
void NFS_THISCALL PushBack_463db0(void* self, void** node) {
    void** const sentinel = &At<void*>(self, 0xc);
    void** const tail = static_cast<void**>(sentinel[1]);
    tail[0] = node;
    sentinel[1] = node;
    node[1] = tail;
    node[0] = sentinel;
}

// 0x00463DD0. Everything on the stack and `ret 0x4`, so stdcall. Takes a node
// out of its list without touching the node's own two words.
void NFS_STDCALL Unlink_463dd0(void** node) {
    void** const next = static_cast<void**>(node[0]);
    void** const previous = static_cast<void**>(node[1]);
    previous[0] = next;
    next[1] = previous;
}

// 0x00463F00. thiscall. Copies the pool's name into thirty-two bytes of its
// own frame, one character at a time, and returns. Nothing else in the
// function touches anything outside that frame, and its one caller -- the
// pool constructor at 0x00464D80 -- reads neither eax nor the frame
// afterwards. What consumed the copy was compiled out of this build.
void NFS_THISCALL MemoryPool_TraceNewPool(void* /*self*/) {}

// 0x00463F90. thiscall, `ret 0x8`. The same shape one level up, and the one
// of these three that is not entirely inert: the name of the allocation in
// flight is copied into forty-eight bytes of frame that nothing reads, and
// then both pending-name globals are cleared. The clearing is the function.
//
// The pair is heap.cpp's kPendingAllocName and kPendingAllocName2; that file
// keeps them to itself, so the addresses are written out here.
void NFS_THISCALL ClearPendingNames_463f90(void* /*self*/, int /*unknown_a*/,
                                           int /*unknown_b*/) {
    Global<const char*>(NFS_AT(bss_0090E680)) = nullptr;
    Global<const char*>(NFS_AT(bss_0090E684)) = nullptr;
}

// 0x004641B0. thiscall, `ret 0x0C`. Opens a script and, when the flag is set,
// arms the parser's message handler with the one at 0x00461B30.
//
// The length handed to the parser is the text's own length plus one, and is
// one even when there is no text at all: the loop the original inlines here
// answers zero for a null pointer and for an empty string alike, which is
// exactly what nfs::str::Length does.
void* NFS_THISCALL Open_4641b0(void* self, const void* source, const char* text,
                               int with_handler) {
    At<unsigned>(self, 0x264) = 0;
    if (with_handler != 0) {
        At<unsigned>(self, 0x264) = ::nfs::script::SpeedScript::BreakpointCallbackWord();
    }
    ScriptOpen(self, source, text, str::Length(text) + 1);
    return self;
}

// 0x00464200. The same, with the handler given outright instead of chosen.
void* NFS_THISCALL Open_464200(void* self, const void* source, const char* text,
                               unsigned handler) {
    At<unsigned>(self, 0x264) = handler;
    ScriptOpen(self, source, text, str::Length(text) + 1);
    return self;
}

// 0x00464260. cdecl. Cuts the text into runs of at most 0x7E characters,
// copies each into its own frame behind a one-byte prefix, terminates it --
// and drops it. Inert for the same reason 0x00463F00 is, and the frame it
// reserves is exactly large enough for the longest run it can make.
void Emit_464260(int /*prefix*/, const char* /*text*/) {}

// 0x004642F0, 0x00464300 and 0x00464310. cdecl. Empty the caller's string and
// answer that nothing was written. Three copies of the same four
// instructions, each one the tail of a different translation unit.
int ClearFirst_4642f0(char* destination) {
    destination[0] = '\0';
    return 0;
}

// 0x00464360. cdecl. Formats onto the console, the sink carrying no buffer at
// all -- the byte at +0x08 is what sends the characters out.
int GameTextFormatter::PrintConsole(const char* format, va_list arguments) {
    Sink sink = {};
    sink.console = 1;
    return FormatInto(&sink, format, arguments);
}

// 0x00464390. The same with a character for the console layer to keep. It is
// widened signed, so anything above 0x7F reaches the layer negative.
int PrintCharV_464390(char attribute, const char* format, va_list arguments) {
    Sink sink = {};
    sink.console = 1;
    sink.character = attribute;
    return FormatInto(&sink, format, arguments);
}

// 0x00464450. cdecl. Formats into a bounded buffer from an argument list
// already made. A size of zero or less writes nothing at all -- not even the
// terminator -- and answers zero.
int FormatV_464450(char* buffer, int size, const char* format,
                   va_list arguments) {
    if (size <= 0) {
        return 0;
    }
    Sink sink = {};
    sink.buffer = buffer;
    sink.limit = size;
    return FormatInto(&sink, format, arguments);
}

// 0x004647E0. The same taking its arguments itself; 37 callers, which is what
// makes it worth writing twice. va_start rather than the address of the last
// named argument by hand, for the reason string/format.cpp gives.
int Format_4647e0(char* buffer, int size, const char* format, ...) {
    if (size <= 0) {
        return 0;
    }
    Sink sink = {};
    sink.buffer = buffer;
    sink.limit = size;

    va_list arguments;
    va_start(arguments, format);
    const int written = FormatInto(&sink, format, arguments);
    va_end(arguments);
    return written;
}

// 0x004658E0. cdecl. Heap_Free tolerates null on its own; this one refuses to
// call it at all, and tail-jumps when it does.
void SlotPool_DeleteSlotPool(void* block) {
    if (block == nullptr) {
        return;
    }
    memory::GeneralHeap::Free(block);
}


// 0x00465A90. Everything on the stack and `ret 0x4`, so stdcall. An
// allocation with no name and no flags, which is pool zero and the top of it.
void* NFS_STDCALL Alloc_465a90(unsigned size) {
    return memory::GeneralHeap::AllocateNamed(size, nullptr, nullptr, 0);
}


}  // namespace nfs::memory

NFS_BIND_CODE(0x00463d80, nfs::memory::Construct_463d80);
NFS_DIAGNOSTIC_CODE(0x00463d80, nfs::memory::Construct_463d80);
NFS_BIND_CODE(0x00463db0, nfs::memory::PushBack_463db0);
NFS_DIAGNOSTIC_CODE(0x00463db0, nfs::memory::PushBack_463db0);
NFS_BIND_CODE(0x00463dd0, nfs::memory::Unlink_463dd0);
NFS_DIAGNOSTIC_CODE(0x00463dd0, nfs::memory::Unlink_463dd0);
NFS_BIND_CODE(0x00463f00, nfs::memory::MemoryPool_TraceNewPool);
NFS_DIAGNOSTIC_CODE(0x00463f00, nfs::memory::MemoryPool_TraceNewPool);
NFS_BIND_CODE(0x00463f90, nfs::memory::ClearPendingNames_463f90);
NFS_DIAGNOSTIC_CODE(0x00463f90, nfs::memory::ClearPendingNames_463f90);
NFS_BIND_CODE(0x004641b0, nfs::memory::Open_4641b0);
NFS_DIAGNOSTIC_CODE(0x004641b0, nfs::memory::Open_4641b0);
NFS_BIND_CODE(0x00464200, nfs::memory::Open_464200);
NFS_DIAGNOSTIC_CODE(0x00464200, nfs::memory::Open_464200);
NFS_BIND_CODE(0x00464260, nfs::memory::Emit_464260);
NFS_DIAGNOSTIC_CODE(0x00464260, nfs::memory::Emit_464260);
NFS_BIND_CODE(0x004642f0, nfs::memory::ClearFirst_4642f0);
NFS_DIAGNOSTIC_CODE(0x004642f0, nfs::memory::ClearFirst_4642f0);
NFS_BIND_CODE(0x00464300, nfs::memory::ClearFirst_4642f0);
NFS_DIAGNOSTIC_CODE(0x00464300, nfs::memory::ClearFirst_4642f0);
NFS_BIND_CODE(0x00464310, nfs::memory::ClearFirst_4642f0);
NFS_DIAGNOSTIC_CODE(0x00464310, nfs::memory::ClearFirst_4642f0);
NFS_BIND_CODE(0x00464360, nfs::memory::GameTextFormatter::PrintConsole);
NFS_DIAGNOSTIC_CODE(0x00464360, nfs::memory::GameTextFormatter::PrintConsole);
NFS_BIND_CODE(0x00464390, nfs::memory::PrintCharV_464390);
NFS_DIAGNOSTIC_CODE(0x00464390, nfs::memory::PrintCharV_464390);
NFS_BIND_CODE(0x00464450, nfs::memory::FormatV_464450);
NFS_DIAGNOSTIC_CODE(0x00464450, nfs::memory::FormatV_464450);
NFS_BIND_CODE(0x004647e0, nfs::memory::Format_4647e0);
NFS_DIAGNOSTIC_CODE(0x004647e0, nfs::memory::Format_4647e0);
NFS_BIND_CODE(0x004658e0, nfs::memory::SlotPool_DeleteSlotPool);
NFS_DIAGNOSTIC_CODE(0x004658e0, nfs::memory::SlotPool_DeleteSlotPool);
NFS_BIND_CODE(0x00465a90, nfs::memory::Alloc_465a90);
NFS_DIAGNOSTIC_CODE(0x00465a90, nfs::memory::Alloc_465a90);
