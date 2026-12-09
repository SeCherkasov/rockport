#include "core/original_data/shared/text_tokens.h"
#include "game/attrib/database/current_database.h"
#include "game/string/numbers/integer_parser.h"
#include "game/string/byte_string.h"
#include "game/attrib/instances/attrib.h"

#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::attrib {
bool NFS_THISCALL DiffersFromSource(void* self);;
using DiffersFromSourceFn = bool NFS_THISCALL(void* self);;
}  // namespace nfs::attrib

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
EntryCursor* NFS_THISCALL CursorCopy(EntryCursor* self, const EntryCursor* other);
}  // namespace nfs::attrib
namespace nfs::sweep25 {
void* NFS_THISCALL CursorValueOrZero(::nfs::attrib::EntryCursor* self, int index);
}  // namespace nfs::sweep25



// 0x0045A8F0, 860 bytes, cdecl, bare `ret`, one stack word -- [esp+0x68] at
// 0x0045A90A with esp at E-0x64, that is [esp_entry+4]. The answer is the byte
// in al: nought on every early exit, one at 0x0045AC3E. Nobody calls it: the
// body is reached by `after-padding` alone and the cross-reference list is
// empty, which is what the name in data/symbols.txt already says with its
// `_Dead`.
//
// It takes one piece of text and writes one attribute value out of it. The
// text is `class.collection.attribute.index:value`, and the body reads it in
// that order with 0x007C6610 -- ::nfs::str::bytes::FindSubstring -- over the two
// one-character needles the image holds: "." at 0x00893CE4 and ":" at
// 0x00893CE0.
//
// The three names become keys the same way three times over (0x0045A936,
// 0x0045A98B, 0x0045A9DF): the length is the distance to the separator, and a
// null pointer or an empty piece gives nought instead of a hash. The hash is
// nfs::HashBufferSeeded over the seed 0xABCDEF00, which is nfs::kHashSeed.
// A piece with no separator after it ends the body with nought.
//
// The fourth piece is a number and not a key. It is copied into a sixteen-byte
// buffer -- `cmp esi,0x10; ja` at 0x0045AA23 is the check that it fits, and the
// terminator goes at [esp+esi+0x4B], one past the copy -- and read back by
// 0x007C6380.
//
// The three keys are then used at three different depths:
//
//   the first two find the collection (nfs::attrib::FindCollection at
//   0x0045AA52, class first). A collection that is not there is not a failure:
//   0x0045AA60 jumps to the epilogue that still answers one, and skips the
//   release because the handle has not been made yet;
//
//   the third finds the attribute, and is tried twice. First as a cursor on the
//   handle (0x0045AA98); if the cursor stands on nothing, or holds nothing, or
//   holds fewer values than the index asks for, or 0x00452C60 says the value
//   has not drifted from its source, the second way is taken instead
//   (0x0045AB08): the class's own field table, through
//   Class::FindFieldAtOrAfter, over the collection's instance data at
//   +0x18. The field's flags are the byte at +0x0E -- bit 2 must be set for the
//   field to count at all, and bit 1 says it is an array, in which case the
//   count at +0x02 of the array is what the index is measured against.
//
// What is written depends on the value type, and the two types that are
// special are named by the two strings in the body: "EA.Reflection.Text" at
// 0x00893CCC and "Attrib.StringKey" at 0x00893CB8. Their hashes are computed
// once and kept at 0x0090DCF4 and 0x0090DCF0, with the pair of bits at
// 0x0090DCF8 saying which of the two has been computed. Text is cleared to a
// null pointer, a string key to four zero words, and anything else is filled
// from the hex text after the colon by 0x004529D0.
//
// 0x004529D0 takes its two arguments in registers and nothing on the stack --
// the text in eax and the destination in ecx, `mov esi,eax; mov edi,ecx` at
// 0x004529D2 -- so it is reached here as NFS_REGPARM3 over three arguments with
// the middle one dead, the same shape nfs::HashBufferSeeded has. The size the
// original loads from the value type just before it (0x0045ABF0) is stored into
// a slot nothing reads again.
//
// Last, the hook at 0x0090DCD8, when it is there, is called with the collection
// and the attribute key.
//
// Both cursors are released the way the original does it, by hand: `dec WORD
// PTR [eax+0x12]` at 0x0045AB00 and 0x0045AC22 is one off CollectionHandle's
// cursor_count and no call at all.
//
// The MSVC exception frame and the state slot it keeps at [esp_entry-0x4] are
// not reproduced -- the module is built -fno-exceptions.

namespace nfs::attrib {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007C6610 -- ::nfs::str::bytes::FindSubstring. Cdecl over two words, bare
// `ret`, now called through the public byte-search interface.

// 0x007C64E0 -- ::nfs::str::bytes::CopyPadded. Cdecl over three words, bare
// `ret`. Ours, hence CodeAt.
// The native 0x007C6380 decimal forwarding call uses IntegerParser::Decimal32.

// 0x00454640 -- nfs::HashString. Cdecl over one word, bare `ret`. Ours, hence
// CodeAt; the same body also stands at 0x005CC240 and 0x004519D0.
using HashStringFn = unsigned(const char* text);

// 0x00456160 -- nfs::sweep25::CursorValueOrZero. Thiscall, one stack word,
// `ret 0x4`. Ours, hence CodeAt.
using CursorValueFn = void* NFS_THISCALL(EntryCursor* self, int index);

// 0x00452C60 -- nfs::attrib::DiffersFromSource. Thiscall, nothing on the
// stack, bare `ret`. Ours, hence CodeAt.
using DiffersFn = bool NFS_THISCALL(EntryCursor* self);


// 0x004529D0 -- hex text into a byte buffer. The text is in eax and the
// destination in ecx, so three regparm arguments with a dead middle one land
// them where the original wants them. Not ours.
using DecodeHexFn = void NFS_REGPARM3(const char* text, unsigned unused_edx,
                                      void* destination);

// The hook at 0x0090DCD8: cdecl over two words.
using NotifyFn = void(Collection* collection, unsigned key);

constexpr auto kNotifyHook = NFS_DATA_LOCATION(data_0090DCD8);
constexpr auto kStringKeyHash = NFS_DATA_LOCATION(data_0090DCF0);
constexpr auto kTextHash = NFS_DATA_LOCATION(data_0090DCF4);
constexpr auto kHashesReady = NFS_DATA_LOCATION(data_0090DCF8);

constexpr auto kDot = NFS_DATA_LOCATION(dotSeparator);         // "."
constexpr auto kColon = NFS_DATA_LOCATION(colonSeparator);       // ":"
constexpr auto kTextName = NFS_DATA_LOCATION(reflectionTextAttributeName);    // "EA.Reflection.Text"
constexpr auto kStringKeyName = NFS_DATA_LOCATION(rdata_00893CB8);  // "Attrib.StringKey"

inline const char* Find(const char* text, unsigned needle) {
    return ::nfs::str::bytes::FindSubstring(
        text, reinterpret_cast<const char*>(needle));
}

// One piece of the path turned into a key: nought for a null pointer or an
// empty piece, the seeded hash otherwise.
inline unsigned KeyOf(const char* piece, unsigned length) {
    if (piece == nullptr || length == 0u) {
        return 0u;
    }
    return ::nfs::HashBufferSeeded(::nfs::kHashSeed, 0, piece, length);
}

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CursorCopyFn = decltype(::nfs::attrib::CursorCopy);

bool Attrib_NotifyChange_Dead(const char* text) {
    const char* const first = text;
    const char* const after_first = Find(first, NFS_LOCATION_ADDRESS(kDot));
    if (after_first == nullptr) {
        return false;
    }
    const char* const second = after_first + 1;
    const unsigned class_key =
        KeyOf(first, static_cast<unsigned>(after_first - first));

    const char* const after_second = Find(second, NFS_LOCATION_ADDRESS(kDot));
    if (after_second == nullptr) {
        return false;
    }
    const char* const third = after_second + 1;
    const unsigned collection_key =
        KeyOf(second, static_cast<unsigned>(after_second - second));

    const char* const after_third = Find(third, NFS_LOCATION_ADDRESS(kDot));
    if (after_third == nullptr) {
        return false;
    }
    const char* const fourth = after_third + 1;
    const unsigned attribute_key =
        KeyOf(third, static_cast<unsigned>(after_third - third));

    const char* const colon = Find(fourth, NFS_LOCATION_ADDRESS(kColon));
    if (colon == nullptr) {
        return false;
    }
    const char* const payload = colon + 1;
    const unsigned span = static_cast<unsigned>(payload - fourth);
    if (span > 0x10u) {
        return false;
    }

    char number[0x10];
    ::nfs::str::bytes::CopyPadded(number, fourth, span - 1u);
    number[span - 1u] = '\0';
    const unsigned index = ::nfs::str::numbers::IntegerParser::Decimal32(number);

    Collection* const collection = FindCollection(class_key, collection_key);
    if (collection == nullptr) {
        return true;
    }

    CollectionHandle handle;
    HandleInit(&handle, collection, 0, nullptr);

    void* const class_object =
        DatabaseFindClass(::nfs::attrib::CurrentDatabase(), class_key);

    EntryCursor cursor;
    HandleFindCursor(&handle, &cursor, attribute_key);

    void* value = nullptr;
    unsigned type_key = 0;

    if (cursor.entry != nullptr && CursorGetCount(&cursor) != 0u &&
        CursorGetCount(&cursor) > index &&
        !::nfs::Named<::nfs::attrib::DiffersFromSourceFn>(&::nfs::attrib::DiffersFromSource)(&cursor)) {
        EntryCursor copy;
        ::nfs::Named<CursorCopyFn>(&::nfs::attrib::CursorCopy)(&copy, &cursor);
        value = ::nfs::Named<CursorValueFn>(&::nfs::sweep25::CursorValueOrZero)(
            &copy, static_cast<int>(index));
        type_key = CursorGetTypeKey(&copy);
        if (copy.handle != nullptr) {
            --copy.handle->cursor_count;
        }
    }

    if (value == nullptr && class_object != nullptr && collection->base != 0) {
        ClassFieldDesc* const field =
            static_cast<Class*>(class_object)->FindFieldAtOrAfter(attribute_key);
        const unsigned char flags = At<unsigned char>(field, 0x0e);
        type_key = At<unsigned>(field, 0x04);
        if ((flags & 0x02u) != 0) {
            unsigned char* const place =
                reinterpret_cast<unsigned char*>(collection->base) +
                At<unsigned short>(field, 0x08);
            if ((flags & 0x01u) != 0) {
                const unsigned count = At<unsigned short>(place, 0x02);
                if (count != 0 && count > index) {
                    value = GetArrayElement(reinterpret_cast<Array*>(place),
                                            static_cast<int>(index));
                }
            } else {
                value = place;
            }
        }
    }

    if (value != nullptr) {
        unsigned ready = Global<unsigned>(NFS_LOCATION_ADDRESS(kHashesReady));
        if ((ready & 0x01u) == 0) {
            ready |= 0x01u;
            Global<unsigned>(NFS_LOCATION_ADDRESS(kHashesReady)) = ready;
            Global<unsigned>(NFS_LOCATION_ADDRESS(kTextHash)) =
                ::nfs::Named<HashStringFn>(&::nfs::HashString)(
                    reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kTextName)));
        }
        if ((ready & 0x02u) == 0) {
            ready |= 0x02u;
            Global<unsigned>(NFS_LOCATION_ADDRESS(kHashesReady)) = ready;
            Global<unsigned>(NFS_LOCATION_ADDRESS(kStringKeyHash)) =
                ::nfs::Named<HashStringFn>(&::nfs::HashString)(
                    reinterpret_cast<const char*>(NFS_LOCATION_ADDRESS(kStringKeyName)));
        }

        ValueType* const type =
            FindValueType(::nfs::attrib::CurrentDatabase(), type_key);
        const unsigned own_key = At<unsigned>(type, 0x00);
        if (Global<unsigned>(NFS_LOCATION_ADDRESS(kTextHash)) == own_key) {
            At<unsigned>(value, 0x00) = 0;
        } else if (Global<unsigned>(NFS_LOCATION_ADDRESS(kStringKeyHash)) == own_key) {
            At<unsigned>(value, 0x0c) = 0;
            At<unsigned>(value, 0x00) = 0;
            At<unsigned>(value, 0x04) = 0;
            At<unsigned>(value, 0x08) = 0;
        } else {
            ::nfs::CodeAt<DecodeHexFn>(0x004529d0u)(payload, 0, value);
        }

        NotifyFn* const notify = Global<NotifyFn*>(NFS_LOCATION_ADDRESS(kNotifyHook));
        if (notify != nullptr) {
            notify(collection, attribute_key);
        }
    }

    if (cursor.handle != nullptr) {
        --cursor.handle->cursor_count;
    }
    HandleRelease(&handle);
    return true;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x0045a8f0, nfs::attrib::Attrib_NotifyChange_Dead);
NFS_DIAGNOSTIC_CODE(0x0045a8f0, nfs::attrib::Attrib_NotifyChange_Dead);
