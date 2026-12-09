#include "core/original_data/shared/text_tokens.h"
#include "game/car/parts/car_part_texture_names.h"
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/language/language_services.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/frontend/widgets/festring.h"
#include "game/text/game_language.h"
#include "game/frontend/garage/feshoppingcartitem.h"

#include <bit>
#include "game/frontend/legacy/class_008b751c.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int NFS_THISCALL HasAttribute_747a50(void* part, unsigned key);
unsigned NFS_STDCALL KeyOf_7afff0(unsigned index);
void* NFS_THISCALL FieldOrDefault_747ac0(void* self, void* key, void* fallback);
void* NFS_THISCALL RowAt_739850(void* self);
}  // namespace nfs::frontend
namespace nfs::memory {
int Format_4647e0(char* buffer, int size, const char* format, ...);
}  // namespace nfs::memory
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep13 {
void* NFS_THISCALL FindOrInsert_7aec00(void* self, unsigned key);
}  // namespace nfs::sweep13
namespace nfs::sweep51 {
unsigned NFS_STDCALL KeyForIndex_7a5f40(unsigned value);
}  // namespace nfs::sweep51

namespace nfs::frontend {
namespace {

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

const char* Text(unsigned address) {
    return ::nfs::OpaqueAt<const char>(address);
}



using HashFn = unsigned(const char* text);
using LengthFn = unsigned(const char* text);

using FormatFn = int(char* buffer, int size, const char* format, ...);

using PostFn = int(void* record, const char* format, ...);

using FieldFn = void* NFS_THISCALL(void* self, void* key, void* fallback);

using HasFieldFn = int NFS_THISCALL(void* self, unsigned key);

using RowFn = void* NFS_THISCALL(void* self);

using KeyForIndexFn = unsigned NFS_STDCALL(unsigned value);

using DeviceLabelFn = unsigned NFS_STDCALL(unsigned device);
using ControlLabelFn = unsigned NFS_STDCALL(unsigned index);

using FindEntryFn = void* NFS_THISCALL(void* self, unsigned number);

using SlotNodeFn = void* NFS_THISCALL(void* self, unsigned slot);

bool FrenchSpacing() {
    return ::nfs::text::GameLanguage::Current() == 1u;
}

const char* Label(unsigned key) {
    return reinterpret_cast<const char*>(
        ::nfs::frontend::FindOrFallback(key));
}

void* FieldOf(void* node, unsigned key) {
    return ::nfs::Named<FieldFn>(&::nfs::frontend::FieldOrDefault_747ac0)(
        node, reinterpret_cast<void*>(key), nullptr);
}

unsigned SettingOf(void* item) {
    return At<unsigned>(item, 0x10);
}

// 0x007B6C58 and 0x007B6C86: the two-part line, entered with its second half
// already in hand.
void PostTwoParts(void* record, unsigned setting, const char* trailing, bool spaced) {
    const char* const leading =
        Label(::nfs::Named<KeyForIndexFn>(&::nfs::sweep51::KeyForIndex_7a5f40)(setting));
    ::nfs::frontend::FEString::Format(
        record, Text(spaced ? NFS_AT(rdata_008B7D34) : NFS_AT(namedValueFormat)), leading, trailing);
}

// 0x007B6ACB and 0x007B6B1B: the three-part line, entered with its last part
// already in hand and its middle part still a key.
void PostThreeParts(void* record, unsigned setting, unsigned middleKey,
                    const char* trailing, bool spaced) {
    const char* const middle = Label(middleKey);
    const char* const leading =
        Label(::nfs::Named<KeyForIndexFn>(&::nfs::sweep51::KeyForIndex_7a5f40)(setting));
    ::nfs::frontend::FEString::Format(record,
                                       Text(spaced ? NFS_AT(rdata_008B7D18) : NFS_AT(rdata_008B7D0C)),
                                       leading, middle, trailing);
}

// 0x007B6B82 and 0x007B6B85: the arm everything unaccounted for falls into.
// The node's own language field when it has one, and a plain row otherwise.
void PostDefault(void* self, void* item, void* node) {
    if (::nfs::Named<HasFieldFn>(&::nfs::frontend::HasAttribute_747a50)(
            node, ::nfs::Named<HashFn>(&::nfs::str::Hash)(Text(NFS_AT(rdata_008B7A64)))) == 0) {
        // 0x007B6C40
        const bool spaced = FrenchSpacing();
        void* const owner = At<void*>(item, 0xc);
        void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
        const unsigned setting = SettingOf(item);
        const char* const trailing = reinterpret_cast<const char*>(
            ::nfs::Named<RowFn>(&::nfs::frontend::RowAt_739850)(owner));
        PostTwoParts(record, setting, trailing, spaced);
        return;
    }

    // 0x007B6BA2
    const bool spaced = FrenchSpacing();
    void* const owner = At<void*>(item, 0xc);
    void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
    const unsigned setting = SettingOf(item);

    const char* const trailing = Label(reinterpret_cast<unsigned>(
        FieldOf(owner, ::nfs::Named<HashFn>(&::nfs::str::Hash)(Text(NFS_AT(rdata_008B7A64))))));
    const char* const leading =
        Label(::nfs::Named<KeyForIndexFn>(&::nfs::sweep51::KeyForIndex_7a5f40)(setting));

    ::nfs::frontend::FEString::Format(
        record, Text(spaced ? NFS_AT(rdata_008B7D34) : NFS_AT(namedValueFormat)), leading, trailing);
}

// 0x007B63BA: a control binding, named by its device and its control.
void PostBinding(void* self, void* item) {
    const unsigned device = At<unsigned>(item, 0x18);
    const int control = At<int>(item, 0x14);

    if (control == 7) {
        const bool spaced = FrenchSpacing();
        void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
        const char* const trailing = Label(0xedd14807u);
        const char* const leading =
            Label(::nfs::Named<DeviceLabelFn>(&::nfs::frontend::KeyOf_7afff0)(device));
        ::nfs::frontend::FEString::Format(
            record, Text(spaced ? NFS_AT(rdata_008B7D34) : NFS_AT(namedValueFormat)), leading,
            trailing);
        return;
    }

    const int origin = attrib::JunkmanSlotOperations::ReadMaxLevel(
        ::nfs::OpaqueAt<void>(NFS_AT(carCustomizationStorage, __builtin_offsetof(::nfs::frontend::CarCustomizeManager, unk_8))), std::bit_cast<int>(device));
    const unsigned index = std::bit_cast<unsigned>(control) - std::bit_cast<unsigned>(origin) + 6u;

    const bool spaced = FrenchSpacing();
    void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
    const char* const trailing = Label(::nfs::CodeAt<ControlLabelFn>(0x007a5ee0u)(static_cast<unsigned>(index)));
    const char* const leading =
        Label(::nfs::Named<DeviceLabelFn>(&::nfs::frontend::KeyOf_7afff0)(device));
    ::nfs::frontend::FEString::Format(
        record, Text(spaced ? NFS_AT(rdata_008B7D34) : NFS_AT(namedValueFormat)), leading, trailing);
}

// 0x007B64CC: setting 78, the speech colour as the node has it.
void PostSpeechColour(void* self, void* item) {
    const bool spaced = FrenchSpacing();
    void* const owner = At<void*>(item, 0xc);
    void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
    const unsigned setting = SettingOf(item);
    const char* const trailing = Label(reinterpret_cast<unsigned>(
        FieldOf(owner, ::nfs::Named<HashFn>(&::nfs::str::Hash)(Text(NFS_AT(rdata_008B7D24))))));
    PostThreeParts(record, setting, 0xb3100a3eu, trailing, spaced);
}

// 0x007B652E: setting 76, the same colour but named by a second lookup whose
// four answers each pick a different label.
void PostChosenColour(void* self, void* item) {
    unsigned middle = 0x452b5481u;
    const unsigned chosen =
        reinterpret_cast<unsigned>(FieldOf(At<void*>(item, 0xc), 0xebb03e66u));
    if (chosen > 0x03437a52u) {
        if (chosen == 0x03797533u) {
            middle = 0xb715070au;
        }
    } else if (chosen == 0x03437a52u) {
        middle = 0x452b5481u;
    } else if (chosen == 0x0000da27u) {
        middle = 0xb3100a3eu;
    } else if (chosen == 0x02daab07u) {
        middle = 0xb6763cdeu;
    }

    const bool spaced = FrenchSpacing();
    void* const owner = At<void*>(item, 0xc);
    const unsigned setting = SettingOf(item);
    void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
    const char* const trailing = Label(reinterpret_cast<unsigned>(
        FieldOf(owner, ::nfs::Named<HashFn>(&::nfs::str::Hash)(Text(NFS_AT(rdata_008B7D24))))));
    PostThreeParts(record, setting, middle, trailing, spaced);
}

// 0x007B663F: setting 113, a control split across two entries of the list at
// 0x009B9EC0. Either entry missing, or either of their nodes empty, and the
// line says so instead.
void PostSplitControl(void* self, void* item) {
    void* const list = ::nfs::OpaqueAt<void>(NFS_AT(carCustomizationStorage));
    void* const firstEntry =
        ::nfs::Named<FindEntryFn>(&::nfs::sweep13::FindOrInsert_7aec00)(list, 0x71u);
    void* const secondEntry =
        ::nfs::Named<FindEntryFn>(&::nfs::sweep13::FindOrInsert_7aec00)(list, 0x72u);
    if (firstEntry == nullptr || secondEntry == nullptr) {
        return;
    }

    void* const firstNode = At<void*>(At<void*>(firstEntry, 0xc), 0xc);
    void* const secondNode = At<void*>(At<void*>(secondEntry, 0xc), 0xc);

    if (firstNode == nullptr || secondNode == nullptr) {
        // 0x007B6716
        const bool spaced = FrenchSpacing();
        void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
        const unsigned setting = SettingOf(item);
        PostTwoParts(record, setting, Label(0xbe434a38u), spaced);
        return;
    }

    const bool spaced = FrenchSpacing();
    const unsigned setting = SettingOf(item);
    void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;

    const char* const second = reinterpret_cast<const char*>(
        ::nfs::Named<RowFn>(&::nfs::frontend::RowAt_739850)(secondNode));
    const char* const first = reinterpret_cast<const char*>(
        ::nfs::Named<RowFn>(&::nfs::frontend::RowAt_739850)(firstNode));
    const char* const leading =
        Label(::nfs::Named<KeyForIndexFn>(&::nfs::sweep51::KeyForIndex_7a5f40)(setting));

    ::nfs::frontend::FEString::Format(record,
                                       Text(spaced ? NFS_AT(rdata_008B7D00) : NFS_AT(rdata_008B7CF4)),
                                       leading, first, second);
}

// 0x007B673C: a named node. Nothing there and the line is three fixed parts;
// otherwise the node's row, with the suffix the inner table gives.
void PostNamedNode(void* self, void* item) {
    void* const owner = At<void*>(item, 0xc);

    if (owner == nullptr) {
        // 0x007B6747
        const bool spaced = FrenchSpacing();
        void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
        const unsigned setting = SettingOf(item);
        const char* const trailing = Label(0x7177dc17u);
        const char* const middle =
            Label(::nfs::Named<KeyForIndexFn>(&::nfs::sweep51::KeyForIndex_7a5f40)(setting));
        const char* const leading = Label(0x955980bcu);
        ::nfs::frontend::FEString::Format(
            record, Text(spaced ? NFS_AT(rdata_008B7CE4) : NFS_AT(rdata_008B7CD8)), leading, middle,
            trailing);
        return;
    }

    // 0x007B67DA. Both of these answers are thrown away; the original asks
    // for them all the same, and 0x00747AC0 is not free of effect.
    FieldOf(owner, 0xebb03e66u);
    void* const refreshedOwner = At<void*>(item, 0xc);
    const unsigned fieldKey = ::nfs::Named<HashFn>(&::nfs::str::Hash)(Text(NFS_AT(nameFieldToken)));
    FieldOf(refreshedOwner, fieldKey);

    const unsigned setting = SettingOf(item);
    unsigned suffix = 0;
    bool suffixed = true;
    switch (setting) {
        case 99u:
        case 107u: suffix = 0x7d212cfau; break;
        case 100u:
        case 108u: suffix = 0x7d212cfbu; break;
        case 101u:
        case 109u: suffix = 0x7d212cfcu; break;
        case 102u:
        case 110u: suffix = 0x7d212cfdu; break;
        case 103u:
        case 111u: suffix = 0x7d212cfeu; break;
        case 104u:
        case 112u: suffix = 0x7d212cffu; break;
        default: suffixed = false; break;
    }

    const bool spaced = FrenchSpacing();
    void* const node = At<void*>(item, 0xc);
    void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
    const unsigned currentSetting = SettingOf(item);

    if (!suffixed) {
        // 0x007B68E4
        const char* const trailing =
            reinterpret_cast<const char*>(::nfs::Named<RowFn>(&::nfs::frontend::RowAt_739850)(node));
        const char* const middle =
            Label(::nfs::Named<KeyForIndexFn>(&::nfs::sweep51::KeyForIndex_7a5f40)(currentSetting));
        const char* const leading = Label(0x955980bcu);
        ::nfs::frontend::FEString::Format(
            record, Text(spaced ? NFS_AT(rdata_008B7D18) : NFS_AT(rdata_008B7D0C)), leading, middle,
            trailing);
        return;
    }

    // 0x007B6845
    const char* const trailing =
        reinterpret_cast<const char*>(::nfs::Named<RowFn>(&::nfs::frontend::RowAt_739850)(node));
    const char* const third = Label(suffix);
    const char* const middle =
        Label(::nfs::Named<KeyForIndexFn>(&::nfs::sweep51::KeyForIndex_7a5f40)(currentSetting));
    const char* const leading = Label(0x955980bcu);
    ::nfs::frontend::FEString::Format(
        record, Text(spaced ? NFS_AT(rdata_008B7CC8) : NFS_AT(rdata_008B7CB8)), leading, middle,
        third, trailing);
}

// 0x007B6B4C: setting 77. An empty node is a line of its own; a node with
// something in it is the default arm.
void PostOptionalNode(void* self, void* item) {
    void* const owner = At<void*>(item, 0xc);
    if (owner != nullptr) {
        PostDefault(self, item, owner);
        return;
    }
    const bool spaced = FrenchSpacing();
    void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
    const unsigned setting = SettingOf(item);
    PostTwoParts(record, setting, Label(0x60a662f5u), spaced);
}

// 0x007B6A50: settings 44, 62 and 63. The node has to carry the field twice
// over -- present, and not nought -- before the language line is written;
// either question answered no and it is the default arm.
void PostLanguageLine(void* self, void* item) {
    void* const firstOwner = At<void*>(item, 0xc);
    const unsigned firstKey = ::nfs::Named<HashFn>(&::nfs::str::Hash)(Text(NFS_AT(carbonFibreMaterialName)));
    if (::nfs::Named<HasFieldFn>(&::nfs::frontend::HasAttribute_747a50)(firstOwner, firstKey) == 0) {
        PostDefault(self, item, At<void*>(item, 0xc));
        return;
    }
    void* const secondOwner = At<void*>(item, 0xc);
    const unsigned secondKey = ::nfs::Named<HashFn>(&::nfs::str::Hash)(Text(NFS_AT(carbonFibreMaterialName)));
    if (FieldOf(secondOwner, secondKey) == nullptr) {
        PostDefault(self, item, At<void*>(item, 0xc));
        return;
    }

    const bool spaced = FrenchSpacing();
    void* const owner = At<void*>(item, 0xc);
    void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
    const unsigned setting = SettingOf(item);
    const char* const trailing = Label(reinterpret_cast<unsigned>(
        FieldOf(owner, ::nfs::Named<HashFn>(&::nfs::str::Hash)(Text(NFS_AT(rdata_008B7A64))))));
    PostThreeParts(record, setting, 0x5415b874u, trailing, spaced);
}

// 0x007B696F: setting 66, the profile name. The name of the slot the list at
// 0x009B9EC0 keeps under 0x42 is not shown at all -- that is the line at
// 0x007B6B53, shared with setting 77.
void PostProfileName(void* self, void* item) {
    void* const owner = At<void*>(item, 0xc);
    if (owner == ::nfs::CodeAt<SlotNodeFn>(0x007a4b10u)(
                     ::nfs::OpaqueAt<void>(NFS_AT(carCustomizationStorage)), 0x42u)) {
        const bool spaced = FrenchSpacing();
        void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
        const unsigned setting = SettingOf(item);
        PostTwoParts(record, setting, Label(0x60a662f5u), spaced);
        return;
    }

    // Native truncates seven bytes even for a nonempty name shorter than six.
    // The existing port preserves this policy; native stack-frame aliasing is external.
    char text[0x40];
    ::nfs::Named<FormatFn>(&::nfs::memory::Format_4647e0)(
        text, 0x40, Text(NFS_AT(singleStringFormat)),
        ::nfs::Named<RowFn>(&::nfs::frontend::RowAt_739850)(At<void*>(item, 0xc)));

    const int length =
        static_cast<int>(::nfs::CodeAt<LengthFn>(0x00460c50u)(text));
    if (length <= 0) {
        return;
    }
    for (int index = length; index >= length - 6; --index) {
        text[index] = '\0';
    }

    const bool spaced = FrenchSpacing();
    void* const node = At<void*>(item, 0xc);
    void* const record = static_cast<volatile FEShoppingCartItem*>(self)->name;
    const unsigned setting = SettingOf(item);

    const int measure = static_cast<signed char>(
        reinterpret_cast<unsigned>(FieldOf(node, 0xeb0101e2u)));
    const char* const leading =
        Label(::nfs::Named<KeyForIndexFn>(&::nfs::sweep51::KeyForIndex_7a5f40)(setting));

    ::nfs::frontend::FEString::Format(record,
                                       Text(spaced ? NFS_AT(rdata_008B7CA8) : NFS_AT(rdata_008B7C9C)),
                                       leading, text, measure);
}

}  // namespace

void FEShoppingCartItem::RefreshCaption() {
    void* const self = this;
    auto* const row = static_cast<volatile FEShoppingCartItem*>(self);
    void* const item = At<void*>(row->pendingPart, 0xc);

    if (At<unsigned char>(item, 0x1c) != 0) {
        PostBinding(self, item);
        return;
    }

    switch (SettingOf(item)) {
        case 44u:
        case 62u:
        case 63u: PostLanguageLine(self, item); return;
        case 66u: PostProfileName(self, item); return;
        case 76u: PostChosenColour(self, item); return;
        case 77u: PostOptionalNode(self, item); return;
        case 78u: PostSpeechColour(self, item); return;
        case 113u: PostSplitControl(self, item); return;
        case 83u:
        case 91u:
        case 99u:
        case 100u:
        case 101u:
        case 102u:
        case 103u:
        case 104u:
        case 107u:
        case 108u:
        case 109u:
        case 110u:
        case 111u:
        case 112u:
        case 115u:
        case 123u: PostNamedNode(self, item); return;
        default: break;
    }

    PostDefault(self, item, At<void*>(item, 0xc));
}

}  // namespace nfs::frontend
