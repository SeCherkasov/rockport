#include "game/memory/runtime_memory.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// AgeListEntries, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline void Write(void* base, int offset, T value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where), sizeof value);
    return value;
}

template <class T>
inline void WriteAt(unsigned address, T value) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    __builtin_memcpy(reinterpret_cast<void*>(where), &value, sizeof value);
}

}  // namespace

// 0x005D9050. thiscall, no stack arguments, no answer.
//
// The object carries one intrusive list: its head is the two words at +0x28,
// next first and previous second, and the last node is therefore the word at
// +0x2C. A node's own two words are at its front, and the thing it stands for
// hangs off +0x8.
//
// The byte at 0x0091DFE0 is a "the list wants one entry" latch. When it is set
// and the list is empty, one entry is made by 0x005D8C40, its +0x8 cleared, and
// it is linked at the tail; the latch goes down either way.
//
// Then the list is walked twice, and both walks step the same way: the node
// after the last is nothing, so the walk reads the next pointer only while
// there is a node left, and the last node is re-read from +0x2C every turn --
// which matters, because the first walk unlinks nodes as it goes.
//
// The first walk retires everything whose state at +0x4 has reached 5: the
// thing itself goes back through 0x00652B00, the node is spliced out of the
// list by hand, and the node goes back through 0x00466440.
//
// The second walk ages what is left. State 0 starts at 1 with both floats
// cleared and nothing else -- it does not get the tick that every other state
// ends with. States 1 through 4 each publish a float at +0xC and then, when the
// float at +0x10 has reached 1.0, move on to the next state and restart it at
// zero. What they publish differs: state 1 publishes zero, state 2 the raw
// float, state 3 exactly 1.0, and state 4 what is left of 1.0.
//
// The compare is `fcomp` against 1.0 with the C0 bit read out of `fnstsw`, so a
// value that is not comparable with 1.0 counts as below it and the state does
// not move. It is written as `>=` here for that reason: `!(x < 1.0f)` would
// move the state on a value that is not a number, and the original does not.
//
// Every state that reaches the tick adds the constant at 0x008A3628 to the
// float at +0x10.
void NFS_THISCALL AgeListEntries_5d9050(void* self) {
    unsigned char* const object = static_cast<unsigned char*>(self);
    unsigned char* const head = object + 0x28;

    if (ReadAt<unsigned char>(NFS_AT(bss_0091DFE0)) != 0) {
        if (Read<unsigned char*>(head, 0) == head) {
            unsigned char* const made =
                static_cast<unsigned char*>(::nfs::CodeAt<void* NFS_STDCALL(int)>(0x005d8c40u)(0));
            Write<unsigned>(made, 8, 0u);
            ::nfs::CodeAt<void NFS_THISCALL(void*, void*)>(0x005d8de0u)(head,
                                                                       made);
        }
        WriteAt<unsigned char>(NFS_AT(bss_0091DFE0), 0);
    }

    unsigned char* node = Read<unsigned char*>(head, 0) == head
                              ? nullptr
                              : Read<unsigned char*>(head, 0);

    while (node != nullptr) {
        unsigned char* const last = Read<unsigned char*>(object, 0x2c);
        unsigned char* const held = Read<unsigned char*>(node, 8);
        unsigned char* const here = node;
        node = node == last ? nullptr : Read<unsigned char*>(node, 0);

        if (Read<int>(held, 4) == 5) {
            ::nfs::memory::runtime::Release(held);
            unsigned char* const next = Read<unsigned char*>(here, 0);
            unsigned char* const previous = Read<unsigned char*>(here, 4);
            Write<unsigned char*>(previous, 0, next);
            Write<unsigned char*>(next, 4, previous);
            ::nfs::memory::PooledListNodes::Release(here);
        }
    }

    unsigned char* walk = Read<unsigned char*>(head, 0) == head
                              ? nullptr
                              : Read<unsigned char*>(head, 0);

    while (walk != nullptr) {
        unsigned char* const last = Read<unsigned char*>(object, 0x2c);
        unsigned char* const held = Read<unsigned char*>(walk, 8);
        walk = walk == last ? nullptr : Read<unsigned char*>(walk, 0);

        const int state = Read<int>(held, 4);
        if (state == 0) {
            Write<int>(held, 4, 1);
            Write<unsigned>(held, 0x10, 0u);
            Write<unsigned>(held, 0xc, 0u);
            continue;
        }

        const float one = ReadAt<float>(NFS_AT(sharedUnitAndBaseInterface));
        bool restart = false;

        if (state == 1) {
            Write<unsigned>(held, 4, 2u);
            Write<unsigned>(held, 0xc, 0u);
            restart = true;
        } else if (state == 2) {
            Write<unsigned>(held, 0xc, Read<unsigned>(held, 0x10));
            if (Read<float>(held, 0x10) >= one) {
                Write<unsigned>(held, 4, 3u);
                restart = true;
            }
        } else if (state == 3) {
            Write<unsigned>(held, 0xc, 0x3f800000u);
            if (Read<float>(held, 0x10) >= one) {
                Write<unsigned>(held, 4, 4u);
                restart = true;
            }
        } else if (state == 4) {
            Write<float>(held, 0xc, one - Read<float>(held, 0x10));
            if (Read<float>(held, 0x10) >= one) {
                Write<unsigned>(held, 4, 5u);
                restart = true;
            }
        }

        if (restart) {
            Write<unsigned>(held, 0x10, 0u);
        }
        Write<float>(held, 0x10,
                     Read<float>(held, 0x10) + ReadAt<float>(NFS_AT(rdata_008A3628)));
    }
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005d9050, nfs::race::AgeListEntries_5d9050);
NFS_DIAGNOSTIC_CODE(0x005d9050, nfs::race::AgeListEntries_5d9050);
