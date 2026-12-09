#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/online_mixed_operands.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/widgets/festring.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/legacy/class_008a1a50.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void PublishField_515c00(void* field, unsigned value);
}  // namespace nfs::frontend
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// FillRowText, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// --- 0x005952B0 ------------------------------------------------------------

// 0x00515D70 -- cdecl; a formatter, so the count of arguments is the format's
// business and only the first two are fixed. `ret`.
using SetTextFn = int (void* field, const char* format, ...);

// 0x00515C00 -- cdecl, two arguments, `ret`.
using SetByHashFn = void(void* field, unsigned key);

// 0x004647E0 -- cdecl, four arguments, `ret`; the last is a double, which is
// what `fld DWORD; fstp QWORD` on the way in says about it.
using FormatNumberFn = int (char* out, int room, int places, double value);

// 0x00404A70 -- thiscall, no stack arguments, `ret`.
using ModeFn = int NFS_THISCALL(void* world);

// 0x0056BB80 HashTable_FindByHash -- the key arrives in edx and nothing in
// eax; MSVC handed it a register of its own choosing.
using FindByHashFn = const char* NFS_REGPARM3(unsigned unused_eax,
                                              unsigned key);

}  // namespace

// ---------------------------------------------------------------------------
// 0x005952B0 -- slot 59 of 0x008A1970: put the three pieces of text on the row
// from the record at +0x50.
//
// thiscall, no stack arguments, `ret`.
//
// The first field, +0x2C, is always the record's own +0x08 through "%s". The
// last, +0x4C, is always the record's +0x10 through "%d".
//
// The middle one, +0x30, has three shapes. When the record's byte at +0x21 is
// clear and the world behind 0x0091E000 is either missing or not in mode 5,
// the field is set by hash 0x0FC1BF40 and nothing is formatted at all.
// Otherwise the number at +0x58 is written into thirty-two bytes of stack with
// +0x5C places, and that text goes out either on its own through "%s" or, when
// +0x54 names something, after the name that hash answers, through "%s %s".
//
// The fallback name is the one hash 0x9BB9CCC3 answers, and it is asked for
// only when the first hash answers nothing.
void NFS_THISCALL FillRowText_5952b0(void* self) {
    auto* const object = static_cast<::nfs::frontend::Class_008A1A50*>(self);
    char text[0x20];

    void* const record = object->field_50;
    ::nfs::frontend::FEString::Format(
        object->field_2c, reinterpret_cast<const char*>(NFS_AT(singleStringFormat)),
        At<void*>(record, 0x08));

    bool spelled = At<unsigned char>(object->field_50, 0x21) != 0;
    if (!spelled) {
        void* const world = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
        if (world != nullptr && ::nfs::CodeAt<ModeFn>(0x00404a70u)(world) == 5) {
            spelled = true;
        }
    }

    if (!spelled) {
        ::nfs::Named<SetByHashFn>(&::nfs::frontend::PublishField_515c00)(object->field_30,
                                               0x0fc1bf40u);
    } else {
        ::nfs::CodeAt<FormatNumberFn>(0x004647e0u)(
            text, 0x20, object->field_5c,
            static_cast<double>(object->field_58));

        const unsigned key = object->field_54;
        if (key != 0) {
            const char* name = ::nfs::CodeAt<FindByHashFn>(0x0056bb80u)(0, key);
            if (name == nullptr) {
                name = ::nfs::CodeAt<FindByHashFn>(0x0056bb80u)(0, 0x9bb9ccc3u);
            }
            ::nfs::frontend::FEString::Format(
                object->field_30,
                reinterpret_cast<const char*>(NFS_AT(twoWordsFormat)), text, name);
        } else {
            ::nfs::frontend::FEString::Format(
                object->field_30,
                reinterpret_cast<const char*>(NFS_AT(singleStringFormat)), text);
        }
    }

    ::nfs::frontend::FEString::Format(
        object->field_4c, reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)),
        At<void*>(object->field_50, 0x10));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005952b0, nfs::frontend::FillRowText_5952b0);
NFS_DIAGNOSTIC_CODE(0x005952b0, nfs::frontend::FillRowText_5952b0);
