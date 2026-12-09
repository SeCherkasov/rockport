#include "game/message/events/arena_storage.h"
#include "game/init/events/race_nis_event.h"
#include "game/message/events/event_scratch.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "game/lua/state/value_stack.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

using nfs::message::EventScratch;

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// Bind, zMain.obj.

namespace nfs::init {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The arena cursor is advanced whatever it held and only then is the old
// value tested.
unsigned Reserve_62b930(unsigned size) {
    const unsigned cursor = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = cursor + size;
    return cursor;
}

// The bare binding: with no values on the Lua stack (0x00605A50) a 0x10
// record is taken and built by a constructor that takes nothing (thiscall,
// bare `ret`). Answers 0.
int BindBare_62b930(void* state, unsigned construct) {
    using MakeFn = void NFS_THISCALL(void* self);
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 0) {
        return 0;
    }
    const unsigned address = Reserve_62b930(0x10u);
    if (address != 0u) {
        ::nfs::CodeAt<MakeFn>(construct)(reinterpret_cast<void*>(address));
    }
    return 0;
}

}  // namespace

// 0x0062C6D0, 91 bytes. The bare binding with 0x00621CC0. Cdecl, one
// stack word, bare `ret`; answers 0. The EH frame only unwinds.
int Bind_62c6d0(void* state) {
    return BindBare_62b930(state, CodeAddress(0x00621cc0u));
}

}  // namespace nfs::init

namespace nfs::init {
// 0x0062C7B0, 91 bytes. The bare binding with 0x00621D60. Cdecl, one
// stack word, bare `ret`; answers 0.
int Bind_62c7b0(void* state) {
    return BindBare_62b930(state, CodeAddress(0x00621d60u));
}

}  // namespace nfs::init

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


}  // namespace

}  // namespace nfs::init

namespace nfs::init {
// 0x0062EC20, 91 bytes. The bare binding with 0x006235D0. Cdecl, one
// stack word, bare `ret`; answers 0.
int Bind_62ec20(void* state) {
    return BindBare_62b930(state, CodeAddress(0x006235d0u));
}

}  // namespace nfs::init

namespace nfs::init {
// 0x006323C0, 91 bytes. EWorldMapOn Lua binding: the bare binding with
// 0x00625AD0. Cdecl, one stack word, bare `ret`; answers 0.
int Bind_6323c0(void* state) {
    return BindBare_62b930(state, CodeAddress(0x00625ad0u));
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
// 0x0060B060, cdecl, two stack words: the number at an index, in st(0).
// 0x00638fb0, thiscall, `ret 0xc`: the event constructor.
using Make6390f0Fn = void* NFS_THISCALL(void* self, int first, int second,
                                        unsigned handle);


}  // namespace

// 0x006390F0, 157 bytes. With exactly two values on the Lua stack
// (0x00605A50) a 0x20-byte record is taken from the queue at 0x00920390;
// when there is one, it is built by 0x00638FB0 from the numbers at 1 and 2
// (0x0060B060), each truncated through _ftol (0x007C4B80), and the handle
// at 0x0091F1B8, read before the numbers. The stack is read from 2 down to
// 1, the order the original pushes in. Cdecl, one stack word, bare `ret`;
// answers 0. The EH frame only unwinds.
int Bind_6390f0(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = address + 0x20u;
    if (address == 0u) {
        return 0;
    }
    const unsigned handle = EventScratch::Word(EventScratch::Slot::SourceKey);
    const int second = ::nfs::math::IntegerConversion::ToInt32(static_cast<::nfs::lua::ValueStack*>(state)->Number(2));
    const int first = ::nfs::math::IntegerConversion::ToInt32(static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    ::nfs::CodeAt<Make6390f0Fn>(0x00638fb0u)(
        reinterpret_cast<void*>(address), first, second, handle);
    return 0;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
// 0x0060B060, cdecl, two stack words: the number at an index, in st(0).
// 0x00639190, thiscall, `ret 0x8`: the event constructor.
using Make6392c0Fn = void* NFS_THISCALL(void* self, float value,
                                        unsigned handle);

}  // namespace

// 0x006392C0, 138 bytes. With exactly one value on the Lua stack
// (0x00605A50) a 0x10-byte record is taken from the queue at 0x00920390;
// when there is one, it is built by 0x00639190 from the number at 1
// (0x0060B060, narrowed by `fstp DWORD`) and the handle at 0x0091F1B8,
// read before the number. Cdecl, one stack word, bare `ret`; answers 0.
// The EH frame only unwinds.
int Bind_6392c0(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 1) {
        return 0;
    }
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = address + 0x10u;
    if (address == 0u) {
        return 0;
    }
    const unsigned handle = EventScratch::Word(EventScratch::Slot::SourceKey);
    volatile float slot =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1);
    const float value = slot;
    ::nfs::CodeAt<Make6392c0Fn>(0x00639190u)(
        reinterpret_cast<void*>(address), value, handle);
    return 0;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
// 0x0060B060, cdecl, two stack words: the number at an index, in st(0).
// 0x00639890, thiscall, `ret 0x14`: the event constructor.
using Make6399f0Fn = void* NFS_THISCALL(void* self, float a, float b,
                                        float c, float d, unsigned handle);

}  // namespace

// 0x006399F0, 183 bytes. With exactly four values on the Lua stack
// (0x00605A50) a 0x20-byte record is taken from the queue at 0x00920390;
// when there is one, it is built by 0x00639890 from the four numbers
// (0x0060B060, each narrowed by `fstp DWORD`) and the handle at 0x0091F1B8,
// read before the numbers. The stack is read from 4 down to 1, the order
// the original pushes in. Cdecl, one stack word, bare `ret`; answers 0.
// The EH frame only unwinds.
int Bind_6399f0(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 4) {
        return 0;
    }
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = address + 0x20u;
    if (address == 0u) {
        return 0;
    }
    const unsigned handle = EventScratch::Word(EventScratch::Slot::SourceKey);
    volatile float slot4 = static_cast<::nfs::lua::ValueStack*>(state)->Number(4);
    const float fourth = slot4;
    volatile float slot3 = static_cast<::nfs::lua::ValueStack*>(state)->Number(3);
    const float third = slot3;
    volatile float slot2 = static_cast<::nfs::lua::ValueStack*>(state)->Number(2);
    const float second = slot2;
    volatile float slot1 = static_cast<::nfs::lua::ValueStack*>(state)->Number(1);
    const float first = slot1;
    ::nfs::CodeAt<Make6399f0Fn>(0x00639890u)(
        reinterpret_cast<void*>(address), first, second, third, fourth,
        handle);
    return 0;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
// 0x0060B060, cdecl, two stack words: the number at an index, in st(0).
// 0x00639ab0, thiscall, `ret 0x8`: the event constructor.
using Make639be0Fn = void* NFS_THISCALL(void* self, float value,
                                        unsigned handle);

}  // namespace

// 0x00639BE0, 138 bytes. With exactly one value on the Lua stack
// (0x00605A50) a 0x10-byte record is taken from the queue at 0x00920390;
// when there is one, it is built by 0x00639AB0 from the number at 1
// (0x0060B060, narrowed by `fstp DWORD`) and the handle at 0x0091F1B8,
// read before the number. Cdecl, one stack word, bare `ret`; answers 0.
// The EH frame only unwinds.
int Bind_639be0(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 1) {
        return 0;
    }
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = address + 0x10u;
    if (address == 0u) {
        return 0;
    }
    const unsigned handle = EventScratch::Word(EventScratch::Slot::SourceKey);
    volatile float slot =
        static_cast<::nfs::lua::ValueStack*>(state)->Number(1);
    const float value = slot;
    ::nfs::CodeAt<Make639be0Fn>(0x00639ab0u)(
        reinterpret_cast<void*>(address), value, handle);
    return 0;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
// 0x0060B060, cdecl, two stack words: the number at an index, in st(0).
// 0x00639d00, thiscall, `ret 0xc`: the event constructor.
using Make639e80Fn = void* NFS_THISCALL(void* self, int first, int second,
                                        unsigned handle);


}  // namespace

// 0x00639E80, 157 bytes. With exactly two values on the Lua stack
// (0x00605A50) a 0x20-byte record is taken from the queue at 0x00920390;
// when there is one, it is built by 0x00639D00 from the numbers at 1 and 2
// (0x0060B060), each truncated through _ftol (0x007C4B80), and the handle
// at 0x0091F1B8, read before the numbers. The stack is read from 2 down to
// 1, the order the original pushes in. Cdecl, one stack word, bare `ret`;
// answers 0. The EH frame only unwinds.
int Bind_639e80(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 2) {
        return 0;
    }
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = address + 0x20u;
    if (address == 0u) {
        return 0;
    }
    const unsigned handle = EventScratch::Word(EventScratch::Slot::SourceKey);
    const int second = ::nfs::math::IntegerConversion::ToInt32(static_cast<::nfs::lua::ValueStack*>(state)->Number(2));
    const int first = ::nfs::math::IntegerConversion::ToInt32(static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    ::nfs::CodeAt<Make639e80Fn>(0x00639d00u)(
        reinterpret_cast<void*>(address), first, second, handle);
    return 0;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
// 0x0060B060, cdecl, two stack words: the number at an index, in st(0).
// 0x00639F20, thiscall, `ret 0x10`: the event constructor.
using Make63a090Fn = void* NFS_THISCALL(void* self, int first, float second,
                                        float third, unsigned handle);


}  // namespace

// 0x0063A090, 170 bytes. With exactly three values on the Lua stack
// (0x00605A50) a 0x20-byte record is taken from the queue at 0x00920390;
// when there is one, it is built by 0x00639F20 from the number at 1
// truncated through _ftol (0x007C4B80), the numbers at 2 and 3 (0x0060B060,
// each narrowed by `fstp DWORD`) and the handle at 0x0091F1B8, read before
// the numbers. The stack is read from 3 down to 1, the order the original
// pushes in. Cdecl, one stack word, bare `ret`; answers 0. The EH frame
// only unwinds.
int Bind_63a090(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 3) {
        return 0;
    }
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = address + 0x20u;
    if (address == 0u) {
        return 0;
    }
    const unsigned handle = EventScratch::Word(EventScratch::Slot::SourceKey);
    volatile float slot3 = static_cast<::nfs::lua::ValueStack*>(state)->Number(3);
    const float third = slot3;
    volatile float slot2 = static_cast<::nfs::lua::ValueStack*>(state)->Number(2);
    const float second = slot2;
    const int first = ::nfs::math::IntegerConversion::ToInt32(static_cast<::nfs::lua::ValueStack*>(state)->Number(1));
    ::nfs::CodeAt<Make63a090Fn>(0x00639f20u)(
        reinterpret_cast<void*>(address), first, second, third, handle);
    return 0;
}

}  // namespace nfs::init

// zMain.obj: the Lua binding that makes the event built by 0x00640F00
// (slot 0 of the table at 0x008F6594).

namespace nfs::init {

// 0x00641590, 215 bytes. With exactly seven values on the Lua stack
// (0x00605A50) a 0x30-byte record is taken from the queue at 0x00920390;
// when there is one, it is built by 0x00640F00 from the borrowed text pointers at 1, 2
// and 3 (0x00614D10), the numbers at 4 and 5 truncated through _ftol
// (0x0060B060, 0x007C4B80) and the text pointers at 6 and 7. The stack is read
// from 7 down to 1, the order the original pushes in. Cdecl, one stack
// word, bare `ret`; answers 0. The EH frame only unwinds.
int Bind_641590(void* state) {
    if (::nfs::lua::ValueStack::Count(static_cast<const ::nfs::lua::ValueStack*>(state)) != 7) {
        return 0;
    }
    const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
    Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = address + 0x30u;
    if (address == 0u) {
        return 0;
    }
    void* const seventh = const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
        static_cast<::nfs::lua::ValueStack*>(state), 7));
    void* const sixth = const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
        static_cast<::nfs::lua::ValueStack*>(state), 6));
    const int fifth = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(5));
    const int fourth = ::nfs::math::IntegerConversion::ToInt32(
        static_cast<::nfs::lua::ValueStack*>(state)->Number(4));
    void* const third = const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
        static_cast<::nfs::lua::ValueStack*>(state), 3));
    void* const second = const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
        static_cast<::nfs::lua::ValueStack*>(state), 2));
    void* const first = const_cast<char*>(::nfs::lua::ScalarTextConversion::Text(
        static_cast<::nfs::lua::ValueStack*>(state), 1));
    RaceNISEvent::ConstructEntry(reinterpret_cast<RaceNISEvent*>(address), first,
        static_cast<const char*>(second), static_cast<const char*>(third),
        static_cast<unsigned>(fourth), static_cast<unsigned>(fifth),
        static_cast<const char*>(sixth), static_cast<const char*>(seventh));
    return 0;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0062c6d0, nfs::init::Bind_62c6d0);
NFS_DIAGNOSTIC_CODE(0x0062c6d0, nfs::init::Bind_62c6d0);
NFS_BIND_CODE(0x0062c7b0, nfs::init::Bind_62c7b0);
NFS_DIAGNOSTIC_CODE(0x0062c7b0, nfs::init::Bind_62c7b0);
NFS_BIND_CODE(0x0062ec20, nfs::init::Bind_62ec20);
NFS_DIAGNOSTIC_CODE(0x0062ec20, nfs::init::Bind_62ec20);
NFS_BIND_CODE(0x006323c0, nfs::init::Bind_6323c0);
NFS_DIAGNOSTIC_CODE(0x006323c0, nfs::init::Bind_6323c0);
NFS_BIND_CODE(0x006390f0, nfs::init::Bind_6390f0);
NFS_DIAGNOSTIC_CODE(0x006390f0, nfs::init::Bind_6390f0);
NFS_BIND_CODE(0x006392c0, nfs::init::Bind_6392c0);
NFS_DIAGNOSTIC_CODE(0x006392c0, nfs::init::Bind_6392c0);
NFS_BIND_CODE(0x006399f0, nfs::init::Bind_6399f0);
NFS_DIAGNOSTIC_CODE(0x006399f0, nfs::init::Bind_6399f0);
NFS_BIND_CODE(0x00639be0, nfs::init::Bind_639be0);
NFS_DIAGNOSTIC_CODE(0x00639be0, nfs::init::Bind_639be0);
NFS_BIND_CODE(0x00639e80, nfs::init::Bind_639e80);
NFS_DIAGNOSTIC_CODE(0x00639e80, nfs::init::Bind_639e80);
NFS_BIND_CODE(0x0063a090, nfs::init::Bind_63a090);
NFS_DIAGNOSTIC_CODE(0x0063a090, nfs::init::Bind_63a090);
NFS_BIND_CODE(0x00641590, nfs::init::Bind_641590);
NFS_DIAGNOSTIC_CODE(0x00641590, nfs::init::Bind_641590);
