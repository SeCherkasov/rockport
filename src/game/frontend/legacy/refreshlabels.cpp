#include "game/frontend/language/package_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_0089e624.h"
#include "core/original_data/shared/objects.h"



// RefreshLabels, zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace


// 0x0052D420 -- thiscall, and the `ret` is 0x005931B0's, because the original
// finishes with `jmp 0x00593910` and that is a thunk to it: bare `ret`, no
// stack arguments. Slot 2 of vtable_0089E624.
//
// Seven labels are refreshed, all the same way: fetch a value, look up the
// text for a hash, and post the pair to the sink. The sink is at
// `this - 0x1C` -- this class is a secondary base, and the object proper
// starts twenty-eight bytes below the pointer the vtable hands out. It is
// re-read before every post, because a post can move it.
//
// 0x0056BC10 takes one argument, the hash. The pointer the original pushes
// before it is not an argument of the lookup at all: MSVC pushes the fourth
// argument of the post first, pushes the hash on top, drops just the hash
// after the call with `add esp,4`, and lets the older slot stand. Reading it
// as a two-argument lookup is the mistake this comment exists to prevent.
//
// Three of the seven hashes depend on the byte at this+0xB4. The original
// writes that as `neg` followed by `sbb r,r`, which leaves all ones when the
// byte was non-zero and zero when it was not, ands a constant into it and adds
// a second: so a set byte asks for the sum of the two constants and a clear
// byte for the second alone. The byte is re-read for each one.
//
// The last two labels use the same hash pair and the same getter and differ
// only in the key they are posted under.
int NFS_THISCALL RefreshLabels_52d420(void* self) {
    auto* const obj = static_cast<::nfs::frontend::Class_0089E624*>(self);
    using PostFn = int (void*, unsigned, unsigned, const void*);
    using ReadFlaggedFn = void* NFS_THISCALL(void*, unsigned);

    unsigned char* const owner = static_cast<unsigned char*>(self) - 0x1c;

    unsigned char* const root =
        At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);

    void* sink = At<void*>(owner, 0);
    const void* value = root + 0x314;
    ::nfs::frontend::FormatPackageText(
        sink, 0x1232703au, ::nfs::frontend::language::LookupText(0xe21d083cu), value);

    sink = At<void*>(owner, 0);
    value = attrib::UserProfile::Name(reinterpret_cast<const attrib::UserProfile*>(root));
    ::nfs::frontend::FormatPackageText(
        sink, 0x1fffb988u, ::nfs::frontend::language::LookupText(0x6031106eu), value);

    unsigned char* const panel =
        At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10) + 0x414;

    sink = At<void*>(owner, 0);
    value = ::nfs::CodeAt<ReadFlaggedFn>(0x00590430u)(panel,
                                                      obj->field_b4);
    ::nfs::frontend::FormatPackageText(
        sink, 0x1fffb989u,
        ::nfs::frontend::language::LookupText(
            (obj->field_b4 != 0 ? 0x10f29243u : 0u) + 0xad0b7f09u),
        value);

    sink = At<void*>(owner, 0);
    value = reinterpret_cast<void*>(static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::TotalBounty(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(panel))));
    ::nfs::frontend::FormatPackageText(
        sink, 0x1fffb98au, ::nfs::frontend::language::LookupText(0x364e4525u), value);

    sink = At<void*>(owner, 0);
    value = reinterpret_cast<void*>(static_cast<unsigned>(::nfs::frontend::FEPlayerCarDB::SumCareerRecordsByKind(reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(panel), static_cast<unsigned char>(obj->field_b4))));
    ::nfs::frontend::FormatPackageText(
        sink, 0x1fffb98bu,
        ::nfs::frontend::language::LookupText(
            (obj->field_b4 != 0 ? 0x01b00560u : 0u) + 0x1e424873u),
        value);

    sink = At<void*>(owner, 0);
    value = ::nfs::CodeAt<ReadFlaggedFn>(0x00590430u)(panel,
                                                      obj->field_b4);
    ::nfs::frontend::FormatPackageText(
        sink, 0x2ecafa80u,
        ::nfs::frontend::language::LookupText(
            (obj->field_b4 != 0 ? 0x52aaf71du : 0u) + 0x3177bb0du),
        value);

    sink = At<void*>(owner, 0);
    value = ::nfs::CodeAt<ReadFlaggedFn>(0x00590430u)(panel,
                                                      obj->field_b4);
    ::nfs::frontend::FormatPackageText(
        sink, 0xbbe88932u,
        ::nfs::frontend::language::LookupText(
            (obj->field_b4 != 0 ? 0x52aaf71du : 0u) + 0x3177bb0du),
        value);

    return static_cast<int>(static_cast<ArrayScroller*>(self)->RefreshWithReply());
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052d420, nfs::frontend::RefreshLabels_52d420);
NFS_DIAGNOSTIC_CODE(0x0052d420, nfs::frontend::RefreshLabels_52d420);
