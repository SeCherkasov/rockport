#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/math/scalar/integer_conversion.h"
#include <bit>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a1f80.h"
#include "game/frontend/online/onlineracer.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned NFS_REGPARM3 FindByHash(unsigned unused_eax, unsigned key);
void* NFS_THISCALL FormatElapsedTime_6547a0(void* self, void* sink, unsigned flags);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str
namespace nfs::world {
unsigned char NFS_THISCALL StateAllows_734fe0(void* self);
}  // namespace nfs::world



// PostTimeLeft, zFe2.obj.

namespace nfs::frontend {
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

}  // namespace

namespace {


}  // namespace

// 0x00594A90, 303 bytes. Posts the time left as a sentence. The poster
// at +0x34 is found once (the first entry of the list at 0x0092D87C, a
// null pointer's table when 0x0092D884 is zero, slot +0x20, then
// _IList::Find 0x005D59F0 on its +0x4 with 0x005650B0). The clock is the
// object held at 0x009B0FA4: a time below 0.0 (0x00735180, `test ah,0x1`
// + `jne` at 0x00594AE9: unordered too) posts nothing; the time is read
// again and rounded (`fstp` at 0x00594AF6), the 128-byte sentence
// zeroed, and nothing is posted when 0x00734FE0 answers true. Otherwise
// time * 4000 + 0.5 goes through _ftol into a timer, spelled by
// 0x006547A0, and "%s!\n%s" (0x008A0DB4, bSPrintf 0x004647C0) joins
// wording 0x862A0519 (else 0x9BB9CCC3; 0x0056BB80 takes the key in edx)
// with it. Slot +0x4 posts it with 1, the key 0x821E6378 when the time is
// strictly above 10.0 (0x00890BF8, `test ah,0x41` + `jne`) and 0x4F79CBA2
// otherwise, then 0, 0, 3. The argument is not read. Thiscall, `ret 0x4`.
using Post594a90SourceFn = void* NFS_THISCALL(void* self);
using Post594a90FindFn = void* NFS_THISCALL(void* self, unsigned key);
using Post594a90BusyFn = unsigned char NFS_THISCALL(void* self);
using Post594a90SpellFn = void* NFS_THISCALL(void* self, void* sink,
                                             unsigned flags);
using Post594a90WordingFn = unsigned NFS_REGPARM3(unsigned unused_eax,
                                                  unsigned key);
using Post594a90FormatFn = int(char* out, const char* format, ...);
using Post594a90PostFn = void NFS_THISCALL(void* self, const char* sentence,
                                           unsigned first, unsigned key,
                                           unsigned icon, unsigned where,
                                           unsigned kind);

void NFS_THISCALL PostTimeLeft_594a90(void* self, unsigned unused) {
    auto* const hud = static_cast<::nfs::frontend::Class_008A1F80*>(self);
    static_cast<void>(unused);
    if (hud->field_34 == nullptr) {
        void* const holder = Global<int>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0
                                 ? *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset))
                                 : ::nfs::Opaque<void*>(nullptr);
        void* const source =
            Slot<Post594a90SourceFn>(holder, 0x20)(holder);
        hud->field_34 = ::nfs::Named<Post594a90FindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(source, 0x4), CodeAddress(0x005650b0u));
    }
    auto* const clock = static_cast<OnlineRacer*>(NFS_OBJ(onlineManagerStorage, .field_04));
    if (!(OnlineRacer::ReadTimeRemaining(clock) >=
          NFS_OBJ(sharedFloatZero))) {
        return;
    }
    volatile float slot = static_cast<float>(
        OnlineRacer::ReadTimeRemaining(clock));
    unsigned sentence[0x20];
    ::nfs::FillWords(sentence, 0u, 0x20);
    if (::nfs::Named<Post594a90BusyFn>(&::nfs::world::StateAllows_734fe0)(clock) != 0) {
        return;
    }
    const float left = slot;
    unsigned timer = static_cast<unsigned>(::nfs::math::IntegerConversion::ToInt32(
        static_cast<long double>(left) * NFS_OBJ(sharedFloat4000) +
        NFS_OBJ(sharedGeneralHalf)));
    char spelled[0x20];
    ::nfs::Named<Post594a90SpellFn>(&::nfs::frontend::FormatElapsedTime_6547a0)(&timer, spelled, 0u);
    unsigned wording =
        ::nfs::Named<Post594a90WordingFn>(&::nfs::frontend::FindByHash)(0u, 0x862a0519u);
    if (wording == 0) {
        wording =
            ::nfs::Named<Post594a90WordingFn>(&::nfs::frontend::FindByHash)(0u, 0x9bb9ccc3u);
    }
    char* const text = reinterpret_cast<char*>(sentence);
    ::nfs::Named<Post594a90FormatFn>(&::nfs::str::Format)(
        text, reinterpret_cast<const char*>(NFS_AT(rdata_008A0DB4)), wording, spelled);
    void* const poster = hud->field_34;
    const unsigned key = left > NFS_OBJ(earlySharedFloatTen, .value) ? 0x821e6378u
                                                          : 0x4f79cba2u;
    Slot<Post594a90PostFn>(poster, 0x4)(poster, text, 1u, key, 0u, 0u, 3u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00594a90, nfs::frontend::PostTimeLeft_594a90);
NFS_DIAGNOSTIC_CODE(0x00594a90, nfs::frontend::PostTimeLeft_594a90);
