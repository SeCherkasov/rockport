#include "game/sim/interface_list_storage.h"
#include "game/init/original_data/owned_record_names.h"
#include "game/runtime/flow/manager.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/message/events/arena_storage.h"
#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/sim/bound_interface_registry.h"
#include "game/init/game_load_completion.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/legacy/class_008a7c88.h"
#include "game/init/legacy/class_008a7ca8.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned char NFS_THISCALL Flag_516980(void* self);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep48 {
void NFS_THISCALL PopModal_5425d0(void* self);
}  // namespace nfs::sweep48



// Construct, zMain.obj.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00625030, 85 bytes. Constructor: +0x4 takes 0x10, +0x0 the vtable
// 0x008A74CC and +0x8 the stack word; then the byte the front end manager
// getter 0x00516E10 (cdecl, no words) answers is set to 1. Answers the
// object. Thiscall, one stack word, `ret 0x4`. The EH frame only unwinds.
void* NFS_THISCALL Construct_625030(void* self, unsigned value) {
    using GetFn = unsigned char*();
    At<unsigned>(self, 0x4) = 0x10u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A74B4, __builtin_offsetof(::nfs::copy::Rdata_008A74B4, field_18));
    At<unsigned>(self, 0x8) = value;
    *::nfs::CodeAt<GetFn>(0x00516e10u)() = 1u;
    return self;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}


// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search638fb0Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find638fb0Fn = void* NFS_THISCALL(void* list, unsigned id);
using Fire638fb0Fn = void NFS_THISCALL(void* self, bool a, bool b);

}  // namespace

// 0x00638FB0, 173 bytes. Constructor of an event that fires as it is made:
// +0x4 takes 0x20, the vtable 0x008A7C30, +0x8 and +0xC two flags and
// +0x10 the handle. With a handle, the simulable of it (pairs 0x0092FEB4,
// count 0x0092FEBC) finds interface 0x00445650, whose slot 0xC takes both
// flags as bools (`setne`), +0x8 first. Answers `self`. Thiscall, three
// stack words, `ret 0xc`; the EH frame only unwinds.
void* NFS_THISCALL Construct_638fb0(void* self, unsigned a, unsigned b,
                                    unsigned handle) {
    At<unsigned>(self, 0x4) = 0x20u;
    At<unsigned>(self, 0x8) = a;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7C20, 0x10);
    At<unsigned>(self, 0xc) = b;
    At<unsigned>(self, 0x10) = handle;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find638fb0Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x00445650u));
                if (face != nullptr) {
                    Slot<Fire638fb0Fn>(face, 0xc)(
                        face, At<unsigned>(self, 0x8) != 0u,
                        At<unsigned>(self, 0xc) != 0u);
                }
            }
        }
    }
    return self;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {


// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search639190Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find639190Fn = void* NFS_THISCALL(void* list, unsigned id);
using Fire639190Fn = void NFS_THISCALL(void* self, unsigned word);

}  // namespace

// 0x00639190, 152 bytes. Constructor of an event that fires as it is made:
// +0x4 takes 0x10, the vtable 0x008A7C38, +0x8 a word and +0xC the handle.
// With a handle, the simulable of it (pairs 0x0092FEB4, count 0x0092FEBC)
// finds interface 0x00445650, whose slot 0x8 takes the word. Answers
// `self`. Thiscall, two stack words, `ret 0x8`; the EH frame only unwinds.
void* NFS_THISCALL Construct_639190(void* self, unsigned word,
                                    unsigned handle) {
    At<unsigned>(self, 0x4) = 0x10u;
    At<unsigned>(self, 0x8) = word;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7C20, 0x18);
    At<unsigned>(self, 0xc) = handle;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find639190Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x00445650u));
                if (face != nullptr) {
                    Slot<Fire639190Fn>(face, 0x8)(
                        face, At<unsigned>(self, 0x8));
                }
            }
        }
    }
    return self;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search639350Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find639350Fn = void* NFS_THISCALL(void* list, unsigned id);
using Fire639350Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00639350, 141 bytes. Constructor of an event that fires as it is made:
// +0x4 takes 0x10, the vtable 0x008A7C40 and +0x8 the handle. With a
// handle, the simulable of it (pairs 0x0092FEB4, count 0x0092FEBC) finds
// interface 0x00405000, whose slot 0x10 is called. Answers `self`.
// Thiscall, one stack word, `ret 0x4`; the EH frame only unwinds.
void* NFS_THISCALL Construct_639350(void* self, unsigned handle) {
    At<unsigned>(self, 0x4) = 0x10u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7C20, 0x20);
    At<unsigned>(self, 0x8) = handle;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find639350Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x00405000u));
                if (face != nullptr) {
                    Slot<Fire639350Fn>(face, 0x10)(face);
                }
            }
        }
    }
    return self;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {


// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search6394d0Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find6394d0Fn = void* NFS_THISCALL(void* list, unsigned id);
using Fire6394d0Fn = void NFS_THISCALL(void* self, unsigned a, unsigned b);

}  // namespace

// 0x006394D0, 163 bytes. Constructor of an event that fires as it is made:
// +0x4 takes 0x20, the vtable 0x008A7C48, +0x8 and +0xC two words and
// +0x10 the handle. With a handle, the simulable of it (pairs 0x0092FEB4,
// count 0x0092FEBC) finds interface 0x00445650, whose slot 0x20 takes
// the two words, +0x8 first. Answers `self`. Thiscall, three stack words,
// `ret 0xc`; the EH frame only unwinds.
void* NFS_THISCALL Construct_6394d0(void* self, unsigned a, unsigned b,
                                    unsigned handle) {
    At<unsigned>(self, 0x4) = 0x20u;
    At<unsigned>(self, 0x8) = a;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7C20, 0x28);
    At<unsigned>(self, 0xc) = b;
    At<unsigned>(self, 0x10) = handle;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find6394d0Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x00445650u));
                if (face != nullptr) {
                    Slot<Fire6394d0Fn>(face, 0x20)(
                        face, At<unsigned>(self, 0x8),
                        At<unsigned>(self, 0xc));
                }
            }
        }
    }
    return self;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {


// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search6396b0Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find6396b0Fn = void* NFS_THISCALL(void* list, unsigned id);
using Fire6396b0Fn = void NFS_THISCALL(void* self, unsigned a, unsigned b);

}  // namespace

// 0x006396B0, 163 bytes. Constructor of an event that fires as it is made:
// +0x4 takes 0x20, the vtable 0x008A7C50, +0x8 and +0xC two words and
// +0x10 the handle. With a handle, the simulable of it (pairs 0x0092FEB4,
// count 0x0092FEBC) finds interface 0x00445650, whose slot 0x24 takes
// the two words, +0x8 first. Answers `self`. Thiscall, three stack words,
// `ret 0xc`; the EH frame only unwinds.
void* NFS_THISCALL Construct_6396b0(void* self, unsigned a, unsigned b,
                                    unsigned handle) {
    At<unsigned>(self, 0x4) = 0x20u;
    At<unsigned>(self, 0x8) = a;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7C20, 0x30);
    At<unsigned>(self, 0xc) = b;
    At<unsigned>(self, 0x10) = handle;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find6396b0Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x00445650u));
                if (face != nullptr) {
                    Slot<Fire6396b0Fn>(face, 0x24)(
                        face, At<unsigned>(self, 0x8),
                        At<unsigned>(self, 0xc));
                }
            }
        }
    }
    return self;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search639890Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find639890Fn = void* NFS_THISCALL(void* list, unsigned id);
using Fire639890Fn = void NFS_THISCALL(void* self, unsigned a, unsigned b,
                                       unsigned c, unsigned d);

}  // namespace

// 0x00639890, 185 bytes. Constructor of an event that fires as it is made:
// +0x4 takes 0x20, the vtable 0x008A7C58, the four words at +0x8..+0x14
// and the handle at +0x18 come from the five stack words. The simulable of
// the handle (pairs 0x0092FEB4, count 0x0092FEBC) finds interface
// 0x00445650, whose slot 0x28 takes the four words in order. Answers
// `self`. Thiscall, five stack words, `ret 0x14`; the EH frame only
// unwinds.
void* NFS_THISCALL Construct_639890(void* self, unsigned a, unsigned b,
                                    unsigned c, unsigned d,
                                    unsigned handle) {
    At<unsigned>(self, 0x4) = 0x20u;
    At<unsigned>(self, 0x8) = a;
    At<unsigned>(self, 0x14) = d;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7C20, 0x38);
    At<unsigned>(self, 0xc) = b;
    At<unsigned>(self, 0x10) = c;
    At<unsigned>(self, 0x18) = handle;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find639890Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x00445650u));
                if (face != nullptr) {
                    Slot<Fire639890Fn>(face, 0x28)(
                        face, At<unsigned>(self, 0x8),
                        At<unsigned>(self, 0xc), At<unsigned>(self, 0x10),
                        At<unsigned>(self, 0x14));
                }
            }
        }
    }
    return self;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {


// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search639ab0Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find639ab0Fn = void* NFS_THISCALL(void* list, unsigned id);
using Fire639ab0Fn = void NFS_THISCALL(void* self, unsigned word);

}  // namespace

// 0x00639AB0, 152 bytes. Constructor of an event that fires as it is made:
// +0x4 takes 0x10, the vtable 0x008A7C60, +0x8 a word and +0xC the handle.
// With a handle, the simulable of it (pairs 0x0092FEB4, count 0x0092FEBC)
// finds interface 0x00445650, whose slot 0x10 takes the word. Answers
// `self`. Thiscall, two stack words, `ret 0x8`; the EH frame only unwinds.
void* NFS_THISCALL Construct_639ab0(void* self, unsigned word,
                                    unsigned handle) {
    At<unsigned>(self, 0x4) = 0x10u;
    At<unsigned>(self, 0x8) = word;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7C20, 0x40);
    At<unsigned>(self, 0xc) = handle;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find639ab0Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x00445650u));
                if (face != nullptr) {
                    Slot<Fire639ab0Fn>(face, 0x10)(
                        face, At<unsigned>(self, 0x8));
                }
            }
        }
    }
    return self;
}

}  // namespace nfs::init

// zMain.obj: the ENISLights constructor (made by ENISLights_MakeEvent_
// Callback and its Lua binding).

namespace nfs::init {
namespace {
using Search639d00Fn = void*(void* first, void* last, unsigned key);
using Find639d00Fn = void* NFS_THISCALL(void* list, unsigned id);
using Mask639d00Fn = void NFS_THISCALL(void* self, unsigned mask);

}  // namespace

// 0x00639D00, 236 bytes. The event is 0x20 bytes (+0x4) with vtable
// 0x008A7C68; the three stack words go to +0x8 (headlights), +0xC (brake
// lights) and +0x10 (the handle). The vehicle interface (0x004040E0) of the
// handle's simulable (0x0092FEB4, 0x0092FEBC pairs) sets the light mask
// 0x7000 through slot 0xA0 when +0x8 is not zero and clears it through slot
// 0xA4 otherwise, then does the same with mask 7 by +0xC. Thiscall, three
// stack words, `ret 0xc`; answers this. The EH frame only unwinds.
void* NFS_THISCALL Construct_639d00(void* self, unsigned head,
                                    unsigned brake, unsigned handle) {
    At<unsigned>(self, 0x4) = 0x20u;
    At<unsigned>(self, 0x8) = head;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7C20, 0x48);
    At<unsigned>(self, 0xc) = brake;
    At<unsigned>(self, 0x10) = handle;
    if (handle == 0u) {
        return self;
    }
    unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
    void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
    if (pair == nullptr) {
        return self;
    }
    void* const simulable = At<void*>(pair, 0x4);
    if (simulable == nullptr) {
        return self;
    }
    void* const vehicle = ::nfs::Named<Find639d00Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(simulable, 0x4), CodeAddress(0x004040e0u));
    if (vehicle == nullptr) {
        return self;
    }
    if (At<unsigned>(self, 0x8) != 0u) {
        Slot<Mask639d00Fn>(vehicle, 0xa0)(vehicle, 0x7000u);
    } else {
        Slot<Mask639d00Fn>(vehicle, 0xa4)(vehicle, 0x7000u);
    }
    if (At<unsigned>(self, 0xc) != 0u) {
        Slot<Mask639d00Fn>(vehicle, 0xa0)(vehicle, 7u);
    } else {
        Slot<Mask639d00Fn>(vehicle, 0xa4)(vehicle, 7u);
    }
    return self;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {
// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63a140Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find63a140Fn = void* NFS_THISCALL(void* list, unsigned id);
using Fire63a140Fn = void NFS_THISCALL(void* self, int on);

}  // namespace

// 0x0063A140, 184 bytes. Constructor of an event that fires as it is made:
// +0x4 takes 0x10, the vtable 0x008A7C78, +0x8 the flag and +0xC the
// handle. With a handle, the simulable of it (pairs 0x0092FEB4, count
// 0x0092FEBC) finds interface 0x00620460, whose slot 0xC takes one when
// the flag is set and zero otherwise. Answers `self`. Thiscall, two stack
// words, `ret 0x8`; the EH frame only unwinds.
void* NFS_THISCALL Construct_63a140(void* self, unsigned flag,
                                    unsigned handle) {
    At<unsigned>(self, 0x4) = 0x10u;
    At<unsigned>(self, 0x8) = flag;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7C20, 0x58);
    At<unsigned>(self, 0xc) = handle;
    if (handle == 0u) {
        return self;
    }
    unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
    void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
    if (pair == nullptr) {
        return self;
    }
    void* const sim = At<void*>(pair, 0x4);
    if (sim == nullptr) {
        return self;
    }
    void* const face = ::nfs::Named<Find63a140Fn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(sim, 0x4), CodeAddress(0x00620460u));
    if (face == nullptr) {
        return self;
    }
    if (At<unsigned>(self, 0x8) != 0u) {
        Slot<Fire63a140Fn>(face, 0xc)(face, 1);
    } else {
        Slot<Fire63a140Fn>(face, 0xc)(face, 0);
    }
    return self;
}

}  // namespace nfs::init



namespace nfs::init {
namespace {

// 0x005D51F0, cdecl, three stack words: the keyed pair search.
using Search63a3f0Fn = void*(void* first, void* last, unsigned key);
// 0x005D59F0, thiscall, `ret 0x4`: _IList::Find.
using Find63a3f0Fn = void* NFS_THISCALL(void* list, unsigned id);
using Fire63a3f0Fn = void NFS_THISCALL(void* self, float value,
                                       unsigned word);

}  // namespace

// 0x0063A3F0, 172 bytes. Constructor of an event that fires as it is made:
// +0x4 takes 0x20, the vtable 0x008A7C80, +0x8 a number, +0xC a word and
// +0x10 the handle. With a handle, the simulable of it (pairs 0x0092FEB4,
// count 0x0092FEBC) finds interface 0x00445650, whose slot 0x14 takes the
// number times the float at 0x0089095C (1/360, narrowed by `fstp DWORD`)
// and the word. The words are copied as they come (`mov`), so the number
// is stored through StoreWord. Answers `self`. Thiscall, three stack
// words, `ret 0xc`; the EH frame only unwinds.
void* NFS_THISCALL Construct_63a3f0(void* self, unsigned number,
                                    unsigned word, unsigned handle) {
    At<unsigned>(self, 0x4) = 0x20u;
    ::nfs::StoreWord(self, 0x8, number);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A7C20, 0x60);
    At<unsigned>(self, 0xc) = word;
    At<unsigned>(self, 0x10) = handle;
    if (handle != 0u) {
        unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
        void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
        if (pair != nullptr) {
            void* const sim = At<void*>(pair, 0x4);
            if (sim != nullptr) {
                void* const face = ::nfs::Named<Find63a3f0Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(sim, 0x4), CodeAddress(0x00445650u));
                if (face != nullptr) {
                    volatile float slot = At<float>(self, 0x8) *
                                          NFS_OBJ(sharedTurnsPerDegree);
                    Slot<Fire63a3f0Fn>(face, 0x14)(face, slot,
                                                   At<unsigned>(self, 0xc));
                }
            }
        }
    }
    return self;
}

}  // namespace nfs::init

// zMain.obj: the EQuitDemo constructor (made by EQuitDemo_MakeEvent_
// Callback).

namespace nfs::init {
namespace {
using Flag63ad30Fn = unsigned char NFS_THISCALL(void* self);
using This63ad30Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x0063AD30, 199 bytes. The event is 0x10 bytes (+0x4) with vtable
// 0x008A7C88 and keeps its stack word at +0x8. The front end (0x0091CADC)
// pops its error package (cFEng::PopErrorPackage) when 0x00516980 says so;
// +0x8 goes to 0x006BCCC0 on 0x009883A4. In game flow state 3
// (0x00925E90) the front end is unloaded (GameFlowManager::UnloadFrontend
// on 0x00925E70); in state 6 a 0x10-byte EQuitToFE (1, 0) is taken from
// the queue at 0x00920390. Thiscall, one stack word, `ret 0x4`; answers
// this. The EH frame only unwinds.
void* NFS_THISCALL Construct_63ad30(void* self, unsigned value) {
    auto* const obj = static_cast<::nfs::init::Class_008A7C88*>(self);
    obj->field_4 = 0x10u;
    obj->field_0 = NFS_AT(rdata_008A7C20, 0x68);
    obj->field_8 = value;
    if (::nfs::Named<Flag63ad30Fn>(&::nfs::frontend::Flag_516980)(
            NFS_OBJ(publishedFrontendController)) != 0) {
        ::nfs::Named<This63ad30Fn>(&::nfs::sweep48::PopModal_5425d0)(NFS_OBJ(publishedFrontendController));
    }
    GameLoadCompletion::RememberDemoExitCode(obj->field_8);
    const unsigned state = NFS_OBJ(publishedGameFlow, .state);
    if (state == 3u) {
        ::nfs::CodeAt<This63ad30Fn>(0x006596e0u)(
            reinterpret_cast<void*>(NFS_AT(publishedGameFlow)));
        return self;
    }
    if (state == 6u) {
        const unsigned address = Global<unsigned>(::nfs::message::EventArenaCursorAddress());
        Global<unsigned>(::nfs::message::EventArenaCursorAddress()) = address + 0x10u;
        if (address != 0u) {
            ::nfs::frontend::QuitToFrontendEvent::ConstructEntry(
                reinterpret_cast<void*>(address), 1u, 0u);
        }
    }
    return self;
}

}  // namespace nfs::init

// zMain.obj: the ESpawnSmackable constructor (made by
// ESpawnSmackable_MakeEvent_Callback).

namespace nfs::init {
namespace {
using Search63b660Fn = void*(void* first, void* last, unsigned key);
using Word63b660Fn = unsigned NFS_THISCALL(void* self);

// The object of a handle among 8-byte pairs at `list` (count at `count`).
void* Lookup63b660(unsigned list, unsigned count, unsigned handle) {
    unsigned char* const first = Global<unsigned char*>(list);
    void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first, first + Global<unsigned>(count) * 8u, handle);
    return pair != nullptr ? At<void*>(pair, 0x4) : nullptr;
}

}  // namespace

// 0x0063B660, 289 bytes. The event is 0x40 bytes (+0x4) with vtable
// 0x008A7CA8; the eleven stack words go to +0x8..+0x24 (eight words), byte
// +0x28, +0x2C and +0x30. When the handle at +0x30 names a simulable
// (0x0092FEB4, 0x0092FEBC pairs), the smackable handle at +0x14 is kept
// only if it names an object (0x00930514, 0x0093051C pairs) whose slot 0xC
// differs from the simulable's slot 0x70; otherwise +0x14 is cleared.
// Thiscall, eleven stack words, `ret 0x2c`; answers this. The EH frame
// only unwinds.
void* NFS_THISCALL Construct_63b660(void* self, unsigned first,
                                    unsigned second, unsigned third,
                                    unsigned smackable, unsigned fifth,
                                    unsigned sixth, unsigned seventh,
                                    unsigned eighth, unsigned char flag,
                                    unsigned tenth, unsigned handle) {
    auto* const obj = static_cast<::nfs::init::Class_008A7CA8*>(self);
    obj->field_4 = 0x40u;
    obj->field_8 = first;
    obj->field_c = second;
    obj->field_10 = third;
    obj->field_14 = smackable;
    obj->field_18 = fifth;
    obj->field_1c = sixth;
    obj->field_20 = seventh;
    obj->field_24 = eighth;
    obj->field_28 = flag;
    obj->field_0 = NFS_AT(spawnSmackableEventBaseTable);
    At<unsigned>(self, 0x2c) = tenth;
    obj->field_30 = handle;
    if (handle == 0u) {
        return self;
    }
    unsigned char* const first_pair = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
    void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first_pair, first_pair + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
    if (pair == nullptr) {
        return self;
    }
    void* const simulable = At<void*>(pair, 0x4);
    if (simulable == nullptr) {
        return self;
    }
    const unsigned held = obj->field_14;
    if (held != 0u) {
        void* const object = Lookup63b660(NFS_AT(carModelIdRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)), NFS_AT(carModelIdRegistry, 0xc), held);
        if (object != nullptr) {
            const unsigned mine = Slot<Word63b660Fn>(object, 0xc)(object);
            if (mine != Slot<Word63b660Fn>(simulable, 0x70)(simulable)) {
                return self;
            }
        }
    }
    obj->field_14 = 0u;
    return self;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00625030, nfs::init::Construct_625030);
NFS_DIAGNOSTIC_CODE(0x00625030, nfs::init::Construct_625030);
NFS_BIND_CODE(0x00638fb0, nfs::init::Construct_638fb0);
NFS_DIAGNOSTIC_CODE(0x00638fb0, nfs::init::Construct_638fb0);
NFS_BIND_CODE(0x00639190, nfs::init::Construct_639190);
NFS_DIAGNOSTIC_CODE(0x00639190, nfs::init::Construct_639190);
NFS_BIND_CODE(0x00639350, nfs::init::Construct_639350);
NFS_DIAGNOSTIC_CODE(0x00639350, nfs::init::Construct_639350);
NFS_BIND_CODE(0x006394d0, nfs::init::Construct_6394d0);
NFS_DIAGNOSTIC_CODE(0x006394d0, nfs::init::Construct_6394d0);
NFS_BIND_CODE(0x006396b0, nfs::init::Construct_6396b0);
NFS_DIAGNOSTIC_CODE(0x006396b0, nfs::init::Construct_6396b0);
NFS_BIND_CODE(0x00639890, nfs::init::Construct_639890);
NFS_DIAGNOSTIC_CODE(0x00639890, nfs::init::Construct_639890);
NFS_BIND_CODE(0x00639ab0, nfs::init::Construct_639ab0);
NFS_DIAGNOSTIC_CODE(0x00639ab0, nfs::init::Construct_639ab0);
NFS_BIND_CODE(0x00639d00, nfs::init::Construct_639d00);
NFS_DIAGNOSTIC_CODE(0x00639d00, nfs::init::Construct_639d00);
NFS_BIND_CODE(0x0063a140, nfs::init::Construct_63a140);
NFS_DIAGNOSTIC_CODE(0x0063a140, nfs::init::Construct_63a140);
NFS_BIND_CODE(0x0063a3f0, nfs::init::Construct_63a3f0);
NFS_DIAGNOSTIC_CODE(0x0063a3f0, nfs::init::Construct_63a3f0);
NFS_BIND_CODE(0x0063ad30, nfs::init::Construct_63ad30);
NFS_DIAGNOSTIC_CODE(0x0063ad30, nfs::init::Construct_63ad30);
NFS_BIND_CODE(0x0063b660, nfs::init::Construct_63b660);
NFS_DIAGNOSTIC_CODE(0x0063b660, nfs::init::Construct_63b660);
