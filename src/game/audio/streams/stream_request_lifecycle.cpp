#include "game/audio/streams/stream_request_lifecycle.h"
#include "core/hook.h"

namespace nfs::audio {
void NFS_REGPARM3 Unlink_4b2730(void*, int, void*);
void* Advance_4b3030(void*);
void restartstream(void*, int);
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Write(unsigned address, unsigned value) { *reinterpret_cast<volatile Word*>(address) = value; }
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
StreamRequestHeader* Header(unsigned address) {
    return reinterpret_cast<StreamRequestHeader*>(address);
}
bool Within(unsigned value, unsigned first, unsigned end) {
    return first > end ? value >= first || value < end : value >= first && value < end;
}

// Keep the physical reply of the existing void cdecl2 provider. Its body and
// public signature are not changed by this request-retirement owner.
unsigned RestartReply(StreamRequestHeader* header, unsigned position) {
    unsigned reply;
    asm volatile("push %%edx\n\tpush %%ecx\n\tcall %c[target]\n\tadd $8,%%esp"
        : "=a"(reply), "+c"(header), "+d"(position)
        : [target] "i"(&restartstream)
        : "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
} // namespace

unsigned StreamRequestLifecycle::ReleaseBlock(void* reader, unsigned* block) {
    volatile unsigned actual[2] = {Address(reader), Address(block)};
    return ReleaseIncoming(actual);
}
unsigned StreamRequestLifecycle::CancelRequest(void* reader, unsigned key) {
    volatile unsigned actual[2] = {Address(reader), key};
    return CancelIncoming(actual);
}

unsigned StreamRequestLifecycle::ReleaseIncoming(volatile unsigned* actual) {
    const unsigned handle = actual[0];
    if (handle == 0) return 0;
    StreamRequestHeader* volatile heldHeader = Header(Read(handle));
    if (heldHeader->tag != 0x4d525453u) return handle;
    const unsigned block = actual[1];
    if (block < heldHeader->wrapOrigin) return block;
    if (block > heldHeader->ringEnd - 8u) return block;
    if (Read(block) == 0xfffffffeu) return block;
    // The size is pending before the marker store, as in the native packet.
    const volatile unsigned bytes = Read(block + 4u);
    Write(block, 0xfffffffeu);
    StreamBufferBudget::Reclaim(reinterpret_cast<StreamBufferBudgetState*>(heldHeader), bytes);
    thread::SystemMutex* const mutex = &heldHeader->mutex;
    thread::SystemMutex::LockNative(mutex);
    const unsigned state = heldHeader->state;
    if (state == 2) heldHeader->state = 1;
    const unsigned reply = thread::SystemMutex::UnlockNative(mutex);
    if (state != 2) return reply;
    if (heldHeader->priorityPending != 0) {
        const unsigned position = heldHeader->priority;
        return RestartReply(heldHeader, position);
    }
    const unsigned position = heldHeader->fallbackPosition;
    return RestartReply(heldHeader, position);
}

unsigned StreamRequestLifecycle::CancelIncoming(volatile unsigned* actual) {
    const unsigned handle = actual[0];
    if (handle == 0) return 0;
    StreamRequestHeader* volatile heldHeader = Header(Read(handle));
    const unsigned tag = heldHeader->tag;
    actual[0] = Address(heldHeader);
    if (tag != 0x4d525453u) return handle;

    thread::SystemMutex::LockNative(&heldHeader->mutex);
    const unsigned key = actual[1];
    const unsigned index = key & 0xffu;
    unsigned cursorBase = 0;
    unsigned low = 0;
    unsigned high = 0;
    bool bail = true;
    if (Signed(index) < Signed(heldHeader->requestCount)) {
        const unsigned entry = heldHeader->requests + index * 0x128u;
        if (key == Read(entry)) {
            const unsigned state = Read(entry + 4u);
            if (state != 0 && state != 4) {
                if (state == 1) {
                    Unlink_4b2730(reinterpret_cast<void*>(entry), 0, heldHeader);
                } else {
                    Write(entry + 4u, 4);
                    const bool head = entry == heldHeader->headRequest;
                    cursorBase = heldHeader->readCursor;
                    low = head ? cursorBase : Read(entry + 0x124u);
                    const unsigned next = Read(entry + 0xcu);
                    high = next != 0 && Read(next + 4u) != 1
                        ? Read(next + 0x124u) : heldHeader->writeCursor;
                    bail = false;
                }
            }
        }
    }
    thread::SystemMutex::UnlockNative(&heldHeader->mutex);
    if (bail || Signed(heldHeader->readerCount) <= 0) return 0;

    unsigned taken = 0;
    unsigned offset = 0;
    StreamRequestHeader* current = heldHeader;
    for (;;) {
        auto* const reader = reinterpret_cast<StreamReader*>(current->readers + offset);
        if (Signed(reader->remainingBytes) > 0) {
            const unsigned cursor = reader->cursor;
            if (Within(cursor, cursorBase, low)) {
                const unsigned wanted = reader->group << 24;
                unsigned walk = low;
                while (walk != high) {
                    if (Read(walk) == 0xffffffffu) {
                        walk = Header(actual[0])->wrapOrigin;
                    } else {
                        const unsigned word = Read(walk + 4u);
                        const unsigned size = word & 0xffffffu;
                        if ((word & 0xff000000u) == wanted) {
                            auto* const mutex = &Header(actual[0])->mutex;
                            thread::SystemMutex::LockNative(mutex);
                            reader->remainingBytes = reader->remainingBytes - size;
                            thread::SystemMutex::UnlockNative(mutex);
                            const volatile unsigned bytes = size;
                            StreamBufferBudget::Reclaim(
                                reinterpret_cast<StreamBufferBudgetState*>(actual[0]), bytes);
                            Write(walk, 0xfffffffeu);
                            Write(walk + 4u, size);
                        }
                        walk += size;
                    }
                }
            } else if (Within(cursor, low, high)) {
                do {
                    auto* const block = static_cast<unsigned*>(Advance_4b3030(reader));
                    ReleaseBlock(reader, block);
                    if (Signed(reader->remainingBytes) <= 0) break;
                } while (Within(reader->cursor, low, high));
            }
        }
        const unsigned count = Header(actual[0])->readerCount;
        ++taken;
        offset += 0x10u;
        if (Signed(taken) >= Signed(count)) return taken;
        current = Header(actual[0]);
    }
}

unsigned StreamRequestLifecycle::ReleaseEntry(void*, unsigned*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[body]\n\tlea 4(%%esp),%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamRequestLifecycle::ReleaseIncoming) : "memory");
}
unsigned StreamRequestLifecycle::CancelEntry(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c[body]\n\tlea 4(%%esp),%%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&StreamRequestLifecycle::CancelIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004bb220, nfs::audio::StreamRequestLifecycle::ReleaseEntry);
NFS_DIAGNOSTIC_CODE(0x004bb220, nfs::audio::StreamRequestLifecycle::ReleaseEntry);
NFS_BIND_CODE(0x004c4690, nfs::audio::StreamRequestLifecycle::CancelEntry);
NFS_DIAGNOSTIC_CODE(0x004c4690, nfs::audio::StreamRequestLifecycle::CancelEntry);
