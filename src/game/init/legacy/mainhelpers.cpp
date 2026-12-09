#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/world/weather/rain_settings_storage.h"
#include "game/world/legacy/rain.h"
#include "game/frontend/career/rival_career_flow.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/legacy/class_008a7028.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void* self, const char* name);
}  // namespace nfs::frontend
namespace nfs::race {
unsigned NFS_THISCALL Elapsed_735840(void* self);
}  // namespace nfs::race
namespace nfs::world {
unsigned char NFS_THISCALL StateAllows_734fe0(void* self);
}  // namespace nfs::world


// Bodies of zMain.obj that have no file of their own yet.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


}  // namespace nfs::init

namespace nfs::init {
// 0x00622600, 97 bytes. Destructor body: vtable 0x008A6DE4; when the flow
// 0x00511A90 answers is present and its +0x4 is 6, it is advanced
// (0x005302C0, asked for the flow a third time); the base vtable
// 0x008A66F8 goes back. Thiscall, no stack words, bare `ret`.
void NFS_THISCALL Destroy_622600(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A6DD4, __builtin_offsetof(::nfs::copy::Rdata_008A6DD4, field_10));
    using ::nfs::frontend::RivalCareerFlow;
    if (RivalCareerFlow::Current() != nullptr &&
        static_cast<volatile RivalCareerFlow*>(RivalCareerFlow::Current())->currentStep == 6) {
        RivalCareerFlow::Advance(RivalCareerFlow::Current());
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

namespace nfs::init {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006233D0, 99 bytes. ENISRain constructor: size 0x10 at +0x4, the stack
// word at +0x8, vtable 0x008A7028; the flag 0x008F86E4 is raised and the
// word, read back from +0x8, goes to 0x0073C970 (cdecl, one word). The EH
// frame only unwinds. Thiscall, one stack word, `ret 0x4`; answers this.
void* NFS_THISCALL Construct_6233d0(void* self, unsigned intensity) {
    auto* const obj = static_cast<::nfs::init::Class_008A7028*>(self);
    obj->field_4 = 0x10u;
    obj->field_8 = intensity;
    obj->field_0 = NFS_AT(rdata_008A7018, __builtin_offsetof(::nfs::copy::Rdata_008A7018, field_10));
    ::nfs::world::RainUpdatesEnabled() = 1u;
    ::nfs::world::Rain::SetIntensityOverrideBits(obj->field_8);
    return self;
}

}  // namespace nfs::init

namespace nfs::init {
// 0x00623500, 97 bytes. ENISScreenFlash constructor: size 0x10 at +0x4,
// vtable 0x008A706C, the stack word at +0x8; when the visual treatment
// 0x006DFAF0 answers exists, the word read back from +0x8 is handed to its
// 0x0073DEF0 (thiscall, `ret 0x4`) as the raw word. Thiscall, one stack
// word, `ret 0x4`; answers this.
void* NFS_THISCALL Construct_623500(void* self, unsigned duration) {
    using TreatmentFn = void*();
    using PulseFn = void NFS_THISCALL(void* treatment, unsigned duration);
    At<unsigned>(self, 0x4) = 0x10u;
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A705C, __builtin_offsetof(::nfs::copy::Rdata_008A705C, field_10));
    At<unsigned>(self, 0x8) = duration;
    void* const treatment = ::nfs::CodeAt<TreatmentFn>(0x006dfaf0u)();
    if (treatment != nullptr) {
        ::nfs::CodeAt<PulseFn>(0x0073def0u)(treatment,
                                            At<unsigned>(self, 0x8));
    }
    return self;
}

}  // namespace nfs::init

namespace nfs::init {
// 0x00625A50, 98 bytes. Destructor body: vtable 0x008A7718; when the
// front end at 0x0091CADC has the package 0x0089FC00 pushed (0x00516B50,
// answer in al) it queues a pop (0x005258B0 with 0); the base vtable
// 0x008A66F8 goes back. Thiscall, no stack words, bare `ret`.
void NFS_THISCALL Destroy_625a50(void* self) {
    using PushedFn = bool NFS_THISCALL(void* fe, const char* name);
    using PopFn = void NFS_THISCALL(void* fe, int count);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A770C, __builtin_offsetof(::nfs::copy::Rdata_008A770C, field_0C));
    if (::nfs::Named<PushedFn>(&::nfs::frontend::NameExists_516b50)(
            NFS_OBJ(publishedFrontendController),
            reinterpret_cast<const char*>(NFS_AT(rdata_0089FC00)))) {
        ::nfs::frontend::ScreenPackageStack::PopAs<PopFn>(NFS_OBJ(publishedFrontendController), 0);
    }
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

namespace nfs::init {

}  // namespace nfs::init

namespace nfs::init {
namespace {
// 0x005CC240, stringhash32: cdecl, one word.
using Hash626e50Fn = unsigned(const char* text);

}  // namespace

// 0x00626E50, 43 bytes. Fills four words: +0x0 the first argument, +0x4
// stringhash32 (0x005CC240) of the second, +0x8 and +0xC the third and
// fourth. Nothing calls it directly; eax is left holding the fourth word,
// not `this`. Thiscall, four stack words, `ret 0x10`.
void NFS_THISCALL Set_626e50(void* self, unsigned first, const char* name,
                             unsigned third, unsigned fourth) {
    At<unsigned>(self, 0x0) = first;
    At<unsigned>(self, 0x4) = ::nfs::Named<Hash626e50Fn>(&::nfs::HashString)(name);
    At<unsigned>(self, 0x8) = third;
    At<unsigned>(self, 0xc) = fourth;
}

}  // namespace nfs::init

namespace nfs::init {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}


}  // namespace


}  // namespace nfs::init

namespace nfs::init {


}  // namespace nfs::init

namespace nfs::init {


}  // namespace nfs::init

namespace nfs::init {
namespace {// Slot +0x20 of the owner of 0x00627560's record: thiscall, one stack word.
using Index627560Fn = unsigned NFS_THISCALL(void* self, int index);

}  // namespace

// 0x00627560, 27 bytes. With +0x4 set, asks slot +0x20 of the owner at
// +0x0 for this record's index, (self - [owner+0x24]) >> 6 (arithmetic),
// and answers it; otherwise 0. Thiscall, bare `ret`.
unsigned NFS_THISCALL Index_627560(void* self) {
    if (At<unsigned>(self, 0x4) == 0u) {
        return 0u;
    }
    void* const owner = At<void*>(self, 0x0);
    const int index = static_cast<int>(reinterpret_cast<unsigned>(self) -
                                       At<unsigned>(owner, 0x24)) >> 6;
    return Slot<Index627560Fn>(owner, 0x20)(owner, index);
}

}  // namespace nfs::init


namespace nfs::init {
namespace {// 0x006CA130: thiscall, two stack words, `ret 0x8`.
using Has627b70Fn = int NFS_THISCALL(void* self, int index, int kind);

}  // namespace

// 0x00627B70, 38 bytes. Answers 1 when the slot word of `index` at
// +0x4468 is set or 0x006CA130 on self with (index, 2) answers non-zero,
// else 0. Thiscall, one stack word, `ret 0x4`.
int NFS_THISCALL Taken_627b70(void* self, int index) {
    if (At<unsigned>(self, 0x4468 + 4u * index) != 0u) {
        return 1;
    }
    if (::nfs::CodeAt<Has627b70Fn>(0x006ca130u)(self, index, 2) != 0) {
        return 1;
    }
    return 0;
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00622600, nfs::init::Destroy_622600);
NFS_DIAGNOSTIC_CODE(0x00622600, nfs::init::Destroy_622600);
NFS_BIND_CODE(0x006233d0, nfs::init::Construct_6233d0);
NFS_DIAGNOSTIC_CODE(0x006233d0, nfs::init::Construct_6233d0);
NFS_BIND_CODE(0x00623500, nfs::init::Construct_623500);
NFS_DIAGNOSTIC_CODE(0x00623500, nfs::init::Construct_623500);
NFS_BIND_CODE(0x00625a50, nfs::init::Destroy_625a50);
NFS_DIAGNOSTIC_CODE(0x00625a50, nfs::init::Destroy_625a50);
NFS_BIND_CODE(0x00626e50, nfs::init::Set_626e50);
NFS_DIAGNOSTIC_CODE(0x00626e50, nfs::init::Set_626e50);
NFS_BIND_CODE(0x00627560, nfs::init::Index_627560);
NFS_DIAGNOSTIC_CODE(0x00627560, nfs::init::Index_627560);
NFS_BIND_CODE(0x00627b70, nfs::init::Taken_627b70);
NFS_DIAGNOSTIC_CODE(0x00627b70, nfs::init::Taken_627b70);
