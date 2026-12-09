#include "game/containers/key_heap_ordering.h"
#include "game/sim/bound_interface_registry.h"
#include "game/race/objects/gameplay_object.h"
#include "game/race/database/race_database.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep09 {
}  // namespace nfs::sweep09



// Ask, Clear, Construct, Delete and others, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// The keyed lookup the racer-info bodies share: the key at +0x0 of the
// info searched among the eight-byte nodes of the table at 0x0092FEB4
// (count at 0x0092FEBC; 0x005D51F0, cdecl begin, end, key), then the
// node's object at +0x4 asked for interface 0x004040E0 on its list at +0x4
// (0x005D59F0, thiscall, `ret 0x4`). Null at any missing step.
using RacerSearchFn = void* (void* begin, void* end, unsigned key);
using RacerFindFn = void* NFS_THISCALL(void* list, unsigned id);

inline void* RacerFace(void* self) {
    const unsigned key = At<unsigned>(self, 0x0);
    if (key == 0u) {
        return nullptr;
    }
    unsigned char* const begin = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
    void* const node = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        begin, begin + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, key);
    if (node == nullptr) {
        return nullptr;
    }
    void* const object = At<void*>(node, 0x4);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::Named<RacerFindFn>(&::nfs::stl::SortedFindValue8)(At<void*>(object, 0x4),
                                                   CodeAddress(0x004040e0u));
}

}  // namespace

// 0x005E9290, 69 bytes. Answers the found interface's slot +0x5C (tail
// call), false when the lookup fails. Thiscall, bare `ret`.
using Ask5e9290SlotFn = bool NFS_THISCALL(void* self);

bool NFS_THISCALL Ask_5e9290(void* self) {
    void* const face = RacerFace(self);
    if (face == nullptr) {
        return false;
    }
    return Slot<Ask5e9290SlotFn>(face, 0x5c)(face);
}

}  // namespace nfs::race

namespace nfs::race {


}  // namespace nfs::race

namespace nfs::race {



}  // namespace nfs::race

namespace nfs::race {


}  // namespace nfs::race

namespace nfs::race {
}  // namespace nfs::race

namespace nfs::race {
}  // namespace nfs::race



namespace nfs::race {
// 0x005E7D60: std::__adjust_heap over eight-byte pairs, cdecl (first,
// hole, length, key, value).
using Adjust5eb3c0Fn = void(unsigned* first, int hole, int length,
                            unsigned key, unsigned value);

// 0x005EB3C0, 52 bytes. std::pop_heap over eight-byte pairs, no size check:
// the last pair is taken out, the front pair moved into its place and
// [first, last - 1) re-heaped with the old last pair. Cdecl (first, last),
// bare `ret`.
void PopHeap_5eb3c0(unsigned* first, unsigned* last) {
    const unsigned key = last[-2];
    const unsigned value = last[-1];
    last[-2] = first[0];
    last[-1] = first[1];
    const int bytes = static_cast<int>(reinterpret_cast<unsigned>(last) -
                                       reinterpret_cast<unsigned>(first));
    ::nfs::containers::KeyHeapOrdering::RestoreGameplayEntries(first, 0, (bytes - 8) >> 3,
                                               key, value);
}

}  // namespace nfs::race

namespace nfs::race {
}  // namespace nfs::race

namespace nfs::race {
}  // namespace nfs::race

namespace nfs::race {
// 0x005EB740, 91 bytes. Finds the key among the 0x10-byte records at
// [+0x3C] (count +0x0, unsigned); the scan stops at an empty record or at
// the end, and in both cases the key is written into the record where it
// stopped -- one past the last when the table is full. A record with bit
// 0 or 1 of +0x4 answers its half-word +0xC as a float (`fild`, `fstp`
// DWORD) divided by the fixed-point scale (0x00527D40, cdecl, int in eax)
// at full width; otherwise 0.0f (0x00890968). Thiscall, `ret 0x4`.
using Value5eb740ScaleFn = int();

long double NFS_THISCALL Value_5eb740(void* self, unsigned key) {
    unsigned char* record = At<unsigned char*>(self, 0x3c);
    const unsigned count = At<unsigned>(self, 0x0);
    bool found = false;
    for (unsigned index = 0; index < count; ++index) {
        const unsigned held = At<unsigned>(record, 0x0);
        if (held == 0u) {
            break;
        }
        if (held == key) {
            found = true;
            break;
        }
        record += 0x10;
    }
    if (!found) {
        At<unsigned>(record, 0x0) = key;
    }
    if ((At<unsigned char>(record, 0x4) & 3u) == 0u) {
        return NFS_OBJ(sharedFloatZero);
    }
    volatile float value =
        static_cast<float>(static_cast<int>(At<unsigned short>(record, 0xc)));
    const int scale = ::nfs::CodeAt<Value5eb740ScaleFn>(0x00527d40u)();
    return static_cast<long double>(value) /
           static_cast<long double>(scale);
}

}  // namespace nfs::race

namespace nfs::race {
// 0x005EB7A0, 91 bytes. The twin of 0x005EB740 reading the half-word at
// +0xE: finds the key among the 0x10-byte records at [+0x3C] (count +0x0),
// writing it where the scan stopped when absent (one past the last when
// full); bit 0 or 1 of +0x4 answers the half-word as a float (`fild`,
// `fstp` DWORD) over the fixed-point scale (0x00527D40, cdecl, int) at
// full width, otherwise 0.0f (0x00890968). Thiscall, `ret 0x4`.
using Value5eb7a0ScaleFn = int();

long double NFS_THISCALL Value_5eb7a0(void* self, unsigned key) {
    unsigned char* record = At<unsigned char*>(self, 0x3c);
    const unsigned count = At<unsigned>(self, 0x0);
    bool found = false;
    for (unsigned index = 0; index < count; ++index) {
        const unsigned held = At<unsigned>(record, 0x0);
        if (held == 0u) {
            break;
        }
        if (held == key) {
            found = true;
            break;
        }
        record += 0x10;
    }
    if (!found) {
        At<unsigned>(record, 0x0) = key;
    }
    if ((At<unsigned char>(record, 0x4) & 3u) == 0u) {
        return NFS_OBJ(sharedFloatZero);
    }
    volatile float value =
        static_cast<float>(static_cast<int>(At<unsigned short>(record, 0xe)));
    const int scale = ::nfs::CodeAt<Value5eb7a0ScaleFn>(0x00527d40u)();
    return static_cast<long double>(value) /
           static_cast<long double>(scale);
}

}  // namespace nfs::race





NFS_BIND_CODE(0x005e9290, nfs::race::Ask_5e9290);
NFS_DIAGNOSTIC_CODE(0x005e9290, nfs::race::Ask_5e9290);
NFS_BIND_CODE(0x005eb3c0, nfs::race::PopHeap_5eb3c0);
NFS_DIAGNOSTIC_CODE(0x005eb3c0, nfs::race::PopHeap_5eb3c0);
NFS_BIND_CODE(0x005eb740, nfs::race::Value_5eb740);
NFS_DIAGNOSTIC_CODE(0x005eb740, nfs::race::Value_5eb740);
NFS_BIND_CODE(0x005eb7a0, nfs::race::Value_5eb7a0);
NFS_DIAGNOSTIC_CODE(0x005eb7a0, nfs::race::Value_5eb7a0);
