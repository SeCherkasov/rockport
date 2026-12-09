#include "game/net/original_data/lan_server_slots.h"
#include "game/world/legacy/palette_quantizer_state.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/input/replay/session.h"
#include "platform/imports.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/quantizers/int_quantizer_descriptor.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/thread/system_mutex.h"
#include "game/frontend/online/onlineracer.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::dead {
long double ScaleCount_654000(int count);
}  // namespace nfs::dead
namespace nfs::input {
unsigned GetData_660100(unsigned expected, unsigned unused);
}  // namespace nfs::input
namespace nfs::net {
int NFS_THISCALL Availability_78b260(void* self);
}  // namespace nfs::net
namespace nfs::sweep13 {
}  // namespace nfs::sweep13


// Bodies of zWorld.obj that have no file of their own yet.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00732C10, 45 bytes. Element of the attribute array at the start of the
// record [+0x8]: the sixteen-byte entry at +0x10 + index * 0x10 when the
// index is below the count (0x00452940, thiscall, unsigned `jae`),
// otherwise Attrib::DefaultDataArea 0x006269B0 (cdecl) with 0x10.
// thiscall, `ret 0x4`.
using Element732c10DefaultFn = void*(unsigned size);

void* NFS_THISCALL Element_732c10(void* self, unsigned index) {
    unsigned char* const record = At<unsigned char*>(self, 0x8);
    if (index < ::nfs::attrib::ArrayGetCount(reinterpret_cast<const ::nfs::attrib::Array*>(record))) {
        return record + (index + 1) * 0x10;
    }
    return ::nfs::Named<Element732c10DefaultFn>(&::nfs::attrib::DefaultValuePtr)(0x10);
}

}  // namespace nfs::world

namespace nfs::world {

// 0x00732DE0, 31 bytes. The given number of bits is read from the stream
// in ecx (0x0078A3A0, thiscall, `ret 0x8`) into a word cleared first, and
// that word is the answer. thiscall, `ret 0x4`.
unsigned NFS_THISCALL Read_732de0(void* self, int count) {
    unsigned value = 0u;
    ::nfs::net::BitStreamRecord::Read(self, &value, count);
    return value;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00732F60, 36 bytes. The value (first argument) is encoded by the coder
// (second argument, as `this` of 0x0078A290, `ret 0x4`) and the code is
// written into `this` with the coder's bit count at +0x12C, which the
// original reads before the encode (0x00732F67) and pushes first, so it is
// the second word of 0x0078A310 (`ret 0x8`). thiscall, `ret 0x8`.
void NFS_THISCALL Write_732f60(void* self, int value, void* coder) {
    const int count = At<int>(coder, 0x12c);
    const int code = reinterpret_cast<const ::nfs::net::IntQuantizerDescriptor144*>(
        coder)->Encode(value);
    ::nfs::net::BitStreamRecord::Write(
        self, static_cast<unsigned>(code), count);
}

}  // namespace nfs::world

namespace nfs::world {

// 0x00733040, 34 bytes. One bit is read from the stream in ecx (0x0078A3A0,
// thiscall, `ret 0x8`, into a word cleared first) and the answer is 1 when
// it came back as 1 (`cmp ecx,0x1; sete al` over a cleared eax).
// thiscall with no stack words, `ret`.
unsigned NFS_THISCALL ReadFlag_733040(void* self) {
    unsigned value = 0u;
    ::nfs::net::BitStreamRecord::Read(self, &value, 1);
    return value == 1u ? 1u : 0u;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00733080, 34 bytes. Eight bits are read the same way and their low
// byte is stored through the argument. thiscall, `ret 0x4`.
void NFS_THISCALL ReadByte_733080(void* self, unsigned char* out) {
    unsigned value = 0u;
    ::nfs::net::BitStreamRecord::Read(self, &value, 8);
    *out = static_cast<unsigned char>(value);
}

}  // namespace nfs::world

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Scale7334c0Fn = long double(int count);
using Done7334c0Fn = void(void* context);

}  // namespace

// 0x007334C0, 145 bytes. The frame step is the tick count [0x0092595C]
// scaled (0x00654000), rounded by its fstp. While the timer +0xFC is above
// 0.0 (`test ah,0x41; jne`) it drops by the step, rounded into place, and
// the wide difference at or below 0.0 (`test ah,0x41; jp`) ends it: timer
// 0.0, factor +0xF8 1.0, and the callback +0x100, when set, called with
// +0x104 and both words cleared. The answer is the rounded step times the
// factor, left wide. Thiscall, `ret`.
long double NFS_THISCALL Step_7334c0(void* self) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    volatile float step = ::nfs::Named<Scale7334c0Fn>(&::nfs::dead::ScaleCount_654000)(
        Global<int>(NFS_AT(bss_0092595C)));
    const float zero = Global<const float>(NFS_AT(sharedFloatZero));
    if (At<float>(at, 0xfc) > zero) {
        const long double left =
            static_cast<long double>(At<float>(at, 0xfc)) - step;
        volatile float stored = left;
        At<float>(at, 0xfc) = stored;
        if (left <= Global<const float>(NFS_AT(sharedFloatZero))) {
            Done7334c0Fn* const done = At<Done7334c0Fn*>(at, 0x100);
            At<float>(at, 0xfc) = 0.0f;
            At<float>(at, 0xf8) = 1.0f;
            if (done != nullptr) {
                done(At<void*>(at, 0x104));
                At<Done7334c0Fn*>(at, 0x100) = nullptr;
                At<void*>(at, 0x104) = nullptr;
            }
        }
    }
    return static_cast<long double>(step) * At<float>(at, 0xf8);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00733590, 33 bytes. While the joylog replays (0x0064C9B0, cdecl) the
// sixteen-bit channel is fetched (0x00660100, cdecl: 0x10, 4); otherwise
// it is recorded (0x00660200, cdecl: 0, 0x10, 4). The callee's eax is the
// answer on both paths. cdecl, `ret`.
using Joylog733590GetFn = unsigned(unsigned expected, unsigned unused);
using Joylog733590AddFn = unsigned(unsigned subject, unsigned first,
                                   unsigned second);

unsigned Joylog_733590() {
    if (::nfs::replay::PlaybackStateWord() != 0u) {
        return ::nfs::Named<Joylog733590GetFn>(&::nfs::input::GetData_660100)(0x10u, 4u);
    }
    return ::nfs::CodeAt<Joylog733590AddFn>(0x00660200u)(0u, 0x10u, 4u);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00734C40, 78 bytes. Under the mutex at [+0xF90] (Lock 0x007EC1BD,
// Unlock 0x007EC1C8, thiscall) packs the state record at +0xE80 into the
// writer (0x00733F40, thiscall, `ret 0xc`, with the byte +0xF9D) and
// writes the byte +0xF9E as one bit (0x0078A310, thiscall on the writer,
// `ret 0x8`). thiscall, `ret 0x8`.
using Pack734c40LockFn = void NFS_THISCALL(void* mutex);
using Pack734c40PackFn = void NFS_THISCALL(void* self, void* writer,
                                           void* data, unsigned flag);

void NFS_THISCALL Pack_734c40(void* self, void* writer, void* data) {
    ::nfs::thread::SystemMutex::Lock(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f90);
    ::nfs::CodeAt<Pack734c40PackFn>(0x00733f40u)(
        static_cast<unsigned char*>(self) + 0xe80, writer, data,
        static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f9d);
    ::nfs::net::BitStreamRecord::Write(
        writer, static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f9e, 1);
    ::nfs::thread::SystemMutex::Unlock(static_cast<::nfs::frontend::OnlineRacer*>(self)->field_f90);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00735650, 35 bytes. True when 0x0078B260 on the object 0x009B42A4
// (thiscall, answers a word) answers non-zero; otherwise true only when the
// field of 0x0078C2A0 on the singleton of 0x0079F090 is zero (`neg; sbb;
// inc`). The caller 0x00761CFC tests al. cdecl, `ret`.
using Ready735650AvailabilityFn = int NFS_THISCALL(void* self);
using Ready735650SingletonFn = void*();
using Ready735650FieldFn = unsigned NFS_THISCALL(void* self);

bool NFS_THISCALL Ready_735650(void* /*self*/) {
    if (::nfs::Named<Ready735650AvailabilityFn>(&::nfs::net::Availability_78b260)(
            reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress())) != 0) {
        return true;
    }
    void* const singleton = ::nfs::net::ReportingRuntime::Global();
    return ::nfs::net::ReportingRuntime::PeerCount(singleton) == 0u;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x007361A0, 61 bytes. Unloads the library whose handle is at
// 0x009B08E8, when there is one: the shutdown hook at 0x009B08F0 is
// called when set (cdecl, no arguments), and FreeLibrary uses import slot
// 0x00890090 (stdcall). The source detaches the four export cells before
// invoking the hook and frees the saved handle to tolerate hook reentry.
// Cdecl, bare `ret`.
using Unload7361a0HookFn = void();
using Unload7361a0FreeFn = int __attribute__((stdcall))(void* module);

void Unload_7361a0() {
    void* const module = Global<void*>(NFS_AT(lanServerModuleHandle));
    if (module == nullptr) {
        return;
    }
    Unload7361a0HookFn* const hook = Global<Unload7361a0HookFn*>(NFS_AT(lanServerStopEntry));
    // StopServer is external and can reenter shutdown/startup. Detach the
    // old module and exports before invoking it; retire only our snapshot.
    Global<void*>(NFS_AT(lanServerModuleHandle)) = nullptr;
    Global<void*>(NFS_AT(lanServerStartEntry)) = nullptr;
    Global<void*>(NFS_AT(lanServerStopEntry)) = nullptr;
    Global<void*>(NFS_AT(lanServerIsRunningEntry)) = nullptr;
    __asm__ volatile("" ::: "memory");
    if (hook != nullptr) {
        hook();
    }
    Global<Unload7361a0FreeFn*>(NFS_IMPORT_AT(FreeLibrary))(module);
}

}  // namespace nfs::world

namespace nfs::sweep41 {

namespace {
template <class T>
T Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

template <class T>
T& GlobalRef(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

void FillDwords(void* destination, unsigned value, unsigned count) {
    __asm__ __volatile__("rep stosl"
                         : "+D"(destination), "+c"(count)
                         : "a"(value)
                         : "memory");
}

}  // namespace

// 0x0073BCD0, cdecl, no arguments. The table at 0x009AF388 is sorted by its
// second word and an index over it is built at 0x009AE4A0, one slot per key
// value from zero to 0xFF.
//
// The sort is a selection sort written out in full: the smallest remaining
// key is found, and if it is not already in place the two twenty-byte records
// are exchanged word by word, in the original's own interleaved order.
//
// The record count at 0x00904A10 is read again on every step of both loops.
// That is not caution of ours: the original reloads it each time and this
// keeps that, because a shorter table part way through would change where the
// loops stop.
//
// Each time the key changes, the slot for the key just finished is given the
// midpoint of the run that carried it, and every key value skipped over is
// given the index the new run starts at. The last slot and the tail up to
// 0x100 are filled the same way after the loop, with the final count.
void inxbuild() {
    int count = Global<int>(::nfs::world::PaletteQuantizerState::CountAddress());
    int lastKey = 0;
    int previousIndex = 0;

    if (count > 0) {
        int index = 0;
        do {
            int limit = Global<int>(::nfs::world::PaletteQuantizerState::CountAddress());
            int smallest = Global<int>(::nfs::Opaque(::nfs::world::PaletteQuantizerState::Address()) +
                                       static_cast<unsigned>(index) * 20 + 4);
            int best = index;

            int scan = index + 1;
            if (scan < limit) {
                for (;;) {
                    const int key = Global<int>(
                        ::nfs::Opaque(::nfs::world::PaletteQuantizerState::Address()) + static_cast<unsigned>(scan) * 20 + 4);
                    if (key < smallest) {
                        best = scan;
                        smallest = key;
                    }
                    limit = Global<int>(::nfs::world::PaletteQuantizerState::CountAddress());
                    ++scan;
                    if (scan >= limit) {
                        break;
                    }
                }
            }

            if (index != best) {
                int* const here = ::nfs::OpaqueAt<int>(
                    ::nfs::Opaque(::nfs::world::PaletteQuantizerState::Address()) + static_cast<unsigned>(index) * 20);
                int* const there = ::nfs::OpaqueAt<int>(
                    ::nfs::Opaque(::nfs::world::PaletteQuantizerState::Address()) + static_cast<unsigned>(best) * 20);
                int carried = there[0];
                there[0] = here[0];
                here[0] = carried;
                carried = there[1];
                there[1] = here[1];
                here[1] = carried;
                carried = there[2];
                there[2] = here[2];
                here[2] = carried;
                carried = there[3];
                there[3] = here[3];
                here[3] = carried;
                carried = there[4];
                there[4] = here[4];
                here[4] = carried;
            }

            if (smallest != lastKey) {
                GlobalRef<int>(::nfs::Opaque(NFS_AT(bss_009AE4A0)) +
                               static_cast<unsigned>(lastKey) * 4) =
                    (previousIndex + index) >> 1;
                if (lastKey + 1 < smallest) {
                    FillDwords(::nfs::OpaqueAt<int>(
                                   ::nfs::Opaque(NFS_AT(bss_009AE4A0)) +
                                   static_cast<unsigned>(lastKey + 1) * 4),
                               static_cast<unsigned>(index),
                               static_cast<unsigned>(smallest - lastKey - 1));
                }
                lastKey = smallest;
                previousIndex = index;
            }

            ++index;
            count = Global<int>(::nfs::world::PaletteQuantizerState::CountAddress());
        } while (index < count);
    }

    GlobalRef<int>(::nfs::Opaque(NFS_AT(bss_009AE4A0)) + static_cast<unsigned>(lastKey) * 4) =
        (count + previousIndex - 1) >> 1;
    if (lastKey + 1 < 0x100) {
        FillDwords(
            ::nfs::OpaqueAt<int>(::nfs::Opaque(NFS_AT(bss_009AE4A0)) +
                                 static_cast<unsigned>(lastKey + 1) * 4),
            static_cast<unsigned>(count - 1),
            static_cast<unsigned>(0x100 - lastKey - 1));
    }
}

}  // namespace nfs::sweep41

namespace nfs::sweep41 {
// 0x0073BE00, cdecl, four arguments. The nearest record of the sorted table
// to the four numbers given, measured as the sum of the four differences
// taken without sign. The answer is the record's fifth word, or -1.
//
// The search starts where the index of the previous body points and walks
// outward in both directions, one step up and one step down per round. The
// table is sorted on the second word, so the moment the plain difference of
// second words -- taken before it is made positive -- is no longer smaller
// than the best distance so far, that direction is finished, and the cursor
// is parked past the end.
//
// Each of the three remaining terms is added and compared in turn, so a
// record that is already worse than the best costs three additions and no
// more. The bound starts at 0x400.
int inxsearch(int first, int key, int third, int fourth) {
    int upward = Global<int>(::nfs::Opaque(NFS_AT(bss_009AE4A0)) + static_cast<unsigned>(key) * 4);
    int downward = upward - 1;
    int best = 0x400;
    int answer = -1;

    for (;;) {
        const int count = Global<int>(::nfs::world::PaletteQuantizerState::CountAddress());
        if (upward < count) {
            const int* const record = ::nfs::OpaqueAt<int>(
                ::nfs::Opaque(::nfs::world::PaletteQuantizerState::Address()) + static_cast<unsigned>(upward) * 20);
            int distance = record[1] - key;
            if (distance >= best) {
                upward = count;
            } else {
                ++upward;
                if (distance < 0) {
                    distance = -distance;
                }
                int term = record[0] - first;
                if (term < 0) {
                    term = -term;
                }
                distance += term;
                if (distance < best) {
                    term = record[2] - third;
                    if (term < 0) {
                        term = -term;
                    }
                    distance += term;
                    if (distance < best) {
                        term = record[3] - fourth;
                        if (term < 0) {
                            term = -term;
                        }
                        distance += term;
                        if (distance < best) {
                            best = distance;
                            answer = record[4];
                        }
                    }
                }
            }
            if (downward < 0) {
                continue;
            }
        } else if (downward < 0) {
            return answer;
        }

        const int* const record = ::nfs::OpaqueAt<int>(
            ::nfs::Opaque(::nfs::world::PaletteQuantizerState::Address()) + static_cast<unsigned>(downward) * 20);
        int distance = key - record[1];
        if (distance >= best) {
            downward = -1;
            continue;
        }
        --downward;
        if (distance < 0) {
            distance = -distance;
        }
        int term = record[0] - first;
        if (term < 0) {
            term = -term;
        }
        distance += term;
        if (distance >= best) {
            continue;
        }
        term = record[2] - third;
        if (term < 0) {
            term = -term;
        }
        distance += term;
        if (distance >= best) {
            continue;
        }
        term = record[3] - fourth;
        if (term < 0) {
            term = -term;
        }
        distance += term;
        if (distance >= best) {
            continue;
        }
        best = distance;
        answer = record[4];
    }
}

}  // namespace nfs::sweep41

NFS_BIND_CODE(0x00732c10, nfs::world::Element_732c10);
NFS_DIAGNOSTIC_CODE(0x00732c10, nfs::world::Element_732c10);
NFS_BIND_CODE(0x00732de0, nfs::world::Read_732de0);
NFS_DIAGNOSTIC_CODE(0x00732de0, nfs::world::Read_732de0);
NFS_BIND_CODE(0x00732f60, nfs::world::Write_732f60);
NFS_DIAGNOSTIC_CODE(0x00732f60, nfs::world::Write_732f60);
NFS_BIND_CODE(0x00733040, nfs::world::ReadFlag_733040);
NFS_DIAGNOSTIC_CODE(0x00733040, nfs::world::ReadFlag_733040);
NFS_BIND_CODE(0x00733080, nfs::world::ReadByte_733080);
NFS_DIAGNOSTIC_CODE(0x00733080, nfs::world::ReadByte_733080);
NFS_BIND_CODE(0x007334c0, nfs::world::Step_7334c0);
NFS_DIAGNOSTIC_CODE(0x007334c0, nfs::world::Step_7334c0);
NFS_BIND_CODE(0x00733590, nfs::world::Joylog_733590);
NFS_DIAGNOSTIC_CODE(0x00733590, nfs::world::Joylog_733590);
NFS_BIND_CODE(0x00734c40, nfs::world::Pack_734c40);
NFS_DIAGNOSTIC_CODE(0x00734c40, nfs::world::Pack_734c40);
NFS_BIND_CODE(0x00735650, nfs::world::Ready_735650);
NFS_DIAGNOSTIC_CODE(0x00735650, nfs::world::Ready_735650);
NFS_BIND_CODE(0x007361a0, nfs::world::Unload_7361a0);
NFS_DIAGNOSTIC_CODE(0x007361a0, nfs::world::Unload_7361a0);
NFS_BIND_CODE(0x0073bcd0, nfs::sweep41::inxbuild);
NFS_DIAGNOSTIC_CODE(0x0073bcd0, nfs::sweep41::inxbuild);
NFS_BIND_CODE(0x0073be00, nfs::sweep41::inxsearch);
NFS_DIAGNOSTIC_CODE(0x0073be00, nfs::sweep41::inxsearch);
