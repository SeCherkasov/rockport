#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/custom_hud_texture_packs.h"
#include "game/frontend/flow/content_mode.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/legacy/feimpounddata.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/frontend/widgets/heat_meter_panel.h"
#include "game/frontend/garage/customize_screen.h"
#include "game/race/parameters/race_parameters.h"
#include "game/frontend/garage/main_screen.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/screens/customize_shopping_cart_screen.h"
#include "game/frontend/garage/customization_parts_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Activate_7a9d60(void* self, unsigned);
void NFS_THISCALL Refresh_573870(void* self);
void* NFS_THISCALL ItemAt_588280(void* self, unsigned index);
}  // namespace nfs::frontend
namespace nfs::race {
}  // namespace nfs::race


// 0x00575b00
                                                 // 0x0056bb20


namespace nfs::frontend {

         // 0x007aeb90
void* NFS_THISCALL RecordAt_56f100(void* self, unsigned char index);
                // 0x0056dbe0
void* NFS_THISCALL FindRecord_56ecc0(void*, unsigned);
                    // 0x0056ecc0
void SelectEntryByKey(void* self, const void* key, char alsoClear);
                    // 0x00524850
unsigned NFS_THISCALL CountMatches_576f10(void* self, unsigned first,
                                          unsigned second);

}  // namespace nfs::frontend

namespace nfs::frontend {

                                // 0x00516c90
                     // 0x0056f210

}  // namespace nfs::frontend


namespace nfs::str {

unsigned HashUpperUnsigned(const char* text);
                             // 0x005af1c0
unsigned Hash(const char* text);
                                          // 0x00460bf0
int CompareNoCase(const char* left, const char* right);
                   // 0x00460dd0
int Format(char* destination, const char* format, ...);
                   // 0x004647c0
unsigned HashFormatted(const char* format, ...);

}  // namespace nfs::str


namespace nfs::sweep22 {

void RememberReturn_589d60(void* screen, unsigned token);

}  // namespace nfs::sweep22

namespace nfs::sweep51 {

namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// ---------------------------------------------------------------- the game

// 0x007C66D0 / 0x007C7250 -- the pair the five-byte relays at 0x00652AD0 and
// 0x00652B00 jump to. Every allocation in this band goes through them.
inline void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

using SlotFn = unsigned NFS_THISCALL(void*);

// 0x007BB560: ret 0x10 over four stack arguments, `this` in ecx. The first is
// the name word the state entries take out of 0x00905EA8..; the last is the
// small id the lookups in this file also speak in.
inline int Bind(void* self, const char* name, unsigned first, unsigned second,
                unsigned id) {
    return static_cast<frontend::CustomizeScreen*>(self)->AppendOption(
        reinterpret_cast<unsigned>(name), first, second, id);
}

inline unsigned Rank(void* owner) {
    return ::nfs::frontend::FindCarRenderRecordIndex(owner);
}

// The settings object. Its flag word at +0x12C and its first byte are read
// all over this band.
inline void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }

// `(flags >> 3) & 1` or `(flags >> 6) & 1`, both taken from one read.
inline bool Deferred() {
    const unsigned flags = At<unsigned>(Settings(), 0x12c);
    return ((flags >> 3) & 1u) != 0u || ((flags >> 6) & 1u) != 0u;
}


}  // namespace

// 0x007BCDB0. Four arms over two flags; only the clear/clear arm keeps the
// answer of the 0x802 bind.
void NFS_THISCALL BindGroup8_7bcdb0(void* self) {
    const bool ranked = Rank(Global<void*>(NFS_AT(carCustomizationStorage, __builtin_offsetof(::nfs::frontend::CarCustomizeManager, field_4)))) == 0x29u;
    const bool set = ::nfs::frontend::customization_mode::IsBackRoom() != 0u;

    if (!set) {
        if (!ranked) {
            Bind(self, Global<const char*>(NFS_AT(data_00905EA8)), 0x6e0ca66cu, 0x055dce1au, 0x801u);
            At<int>(self, 0x1a8) =
                Bind(self, Global<const char*>(NFS_AT(data_00905EA8)), 0x3987d054u, 0xbaef8282u, 0x802u);
        }
        Bind(self, Global<const char*>(NFS_AT(data_00905EA8)), 0x3e31ba56u, 0xbfa7d7c4u, 0x803u);
    } else {
        if (!ranked) {
            Bind(self, Global<const char*>(NFS_AT(data_00905EA8)), 0x73272ed2u, 0x055dce1au, 0x801u);
            Bind(self, Global<const char*>(NFS_AT(data_00905EA8)), 0xc61c8d3au, 0xbaef8282u, 0x802u);
        }
        Bind(self, Global<const char*>(NFS_AT(data_00905EA8)), 0xe69d4f7cu, 0xbfa7d7c4u, 0x803u);
    }
}
void UnLoadCustomHUDPacksAndTextures();
void* NFS_THISCALL Construct_7bce90(void* self, const void* source);
namespace {

// The step every announce body repeats: a 0x5C record off the heap, the
// vtable it names written over the one the constructor left, and the poster
// at 0x00588570 told about it. A record that could not be taken is posted as
// a null pointer, which is what the original does.
unsigned NFS_THISCALL PostNew(void* self, unsigned vtable) {
    void* const record = Allocate(0x5cu);
    if (record != nullptr) {
        static_cast<::nfs::frontend::FEToggleWidget*>(record)->Initialize(1u);
        At<unsigned>(record, 0x00) = vtable;
    }
    return ::nfs::CodeAt<unsigned NFS_THISCALL(void*, void*, unsigned)>(0x00588570u)(self, record, 1u);
}

inline bool Ready(void* self) {
    return static_cast<unsigned char>(reinterpret_cast<const ::nfs::race::RaceParameters*>(At<void*>(self, 0x128))->RecordBit()) != 0u;
}

// The second gate of the long arms: bit 2 of the flag word together with the
// first byte of the settings object.
inline bool Stopped() {
    void* const settings = Settings();
    return (At<unsigned>(settings, 0x12c) & 4u) != 0u &&
           At<unsigned char>(settings, 0x00) == 2u;
}

// The deferred arm hands the byte on by address, which is why it has to be a
// variable and not a constant.
inline void Defer(void* self, unsigned char pending) {
    static_cast<::nfs::frontend::UIWidgetMenu*>(self)->BuildOnlineSettingsRows(
        reinterpret_cast<const char*>(&pending));
}

}  // namespace

// 0x007AC8B0.
void NFS_THISCALL Announce_7ac8b0(void* self) {
    if (Deferred()) {
        Defer(self, 1u);
        At<unsigned char>(Settings(), 0x190) = 3u;
        return;
    }
    if (Ready(self)) {
        PostNew(self, NFS_AT(rdata_008B7670, 0x258));
    }
    PostNew(self, NFS_AT(rdata_008B7670, 0x21c));
    PostNew(self, NFS_AT(rdata_008B7670, 0x1e0));
    if (Stopped()) {
        return;
    }
    PostNew(self, NFS_AT(rdata_008B7670, 0x12c));
    PostNew(self, NFS_AT(rdata_008B7670, 0x168));
    PostNew(self, NFS_AT(rdata_008B7670, 0x1a4));
}

// 0x007ACAD0.
void NFS_THISCALL Announce_7acad0(void* self) {
    if (Deferred()) {
        Defer(self, 0u);
        At<unsigned char>(Settings(), 0x190) = 1u;
        return;
    }
    if (Ready(self)) {
        PostNew(self, NFS_AT(rdata_008B7670, 0x258));
    }
    PostNew(self, NFS_AT(rdata_008B7670, 0x1e0));
    if (Stopped()) {
        return;
    }
    PostNew(self, NFS_AT(rdata_008B7670, 0x12c));
    PostNew(self, NFS_AT(rdata_008B7670, 0x168));
    PostNew(self, NFS_AT(rdata_008B7670, 0x1a4));
}

// 0x007ACCB0.
void NFS_THISCALL Announce_7accb0(void* self) {
    if (Deferred()) {
        Defer(self, 0u);
        At<unsigned char>(Settings(), 0x190) = 1u;
        return;
    }
    if (Ready(self)) {
        PostNew(self, NFS_AT(rdata_008B7670, 0x258));
    }
    if (Stopped()) {
        return;
    }
    PostNew(self, NFS_AT(rdata_008B7670, 0x12c));
    PostNew(self, NFS_AT(rdata_008B7670, 0x168));
    PostNew(self, NFS_AT(rdata_008B7670, 0x1a4));
}

// 0x007ACE50. The only one that keeps what the poster gave back: the answer
// names a row, the row takes the hash of a name at 0x008A0BB0 at +0x58, and
// slot 8 of the row is then called with nothing.
void NFS_THISCALL Announce_7ace50(void* self) {
    if (Deferred()) {
        Defer(self, 0u);
        if (Ready(self)) {
            PostNew(self, NFS_AT(rdata_008B7670, 0x258));
        }
        PostNew(self, NFS_AT(rdata_008B7670, 0x21c));
        return;
    }
    if (Ready(self)) {
        PostNew(self, NFS_AT(rdata_008B7670, 0x258));
    }
    PostNew(self, NFS_AT(rdata_008B7670, 0x12c));

    const unsigned token = PostNew(self, NFS_AT(rdata_008B7670, 0x21c));
    const unsigned hash = ::nfs::str::HashUpperUnsigned(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0BAC, 0x4)));
    using EntryFn = void* NFS_THISCALL(void*, unsigned);
    void* const row = ::nfs::Named<EntryFn>(&::nfs::frontend::ItemAt_588280)(self, token);
    At<unsigned>(row, 0x58) = hash;
    void* const again = ::nfs::Named<EntryFn>(&::nfs::frontend::ItemAt_588280)(self, token);
    void* const* const vtable = *reinterpret_cast<void* const* const*>(again);
    reinterpret_cast<SlotFn*>(vtable[8])(again);

    PostNew(self, NFS_AT(rdata_008B7670, 0x1e0));
    PostNew(self, NFS_AT(rdata_008B7670, 0x168));
    PostNew(self, NFS_AT(rdata_008B7670, 0x1a4));
}

// 0x007AD0F0.
void NFS_THISCALL Announce_7ad0f0(void* self) {
    if (Deferred()) {
        Defer(self, 0u);
        if (Ready(self)) {
            PostNew(self, NFS_AT(rdata_008B7670, 0x258));
        }
        return;
    }
    if (Ready(self)) {
        PostNew(self, NFS_AT(rdata_008B7670, 0x258));
    }
    PostNew(self, NFS_AT(rdata_008B7670, 0x1e0));
    if (Stopped()) {
        return;
    }
    PostNew(self, NFS_AT(rdata_008B7670, 0x12c));
    PostNew(self, NFS_AT(rdata_008B7670, 0x168));
    PostNew(self, NFS_AT(rdata_008B7670, 0x1a4));
}

// 0x007AD310. No second gate at all.
void NFS_THISCALL Announce_7ad310(void* self) {
    if (Deferred()) {
        Defer(self, 0u);
        if (Ready(self)) {
            PostNew(self, NFS_AT(rdata_008B7670, 0x258));
        }
        return;
    }
    if (Ready(self)) {
        PostNew(self, NFS_AT(rdata_008B7670, 0x258));
    }
    PostNew(self, NFS_AT(rdata_008B7670, 0x1e0));
}

// 0x007A7030. The word at 0x00905ED8 chooses; two of its six arms then ask
// the object's own field at +0x148, and an arm that falls off the end of the
// first of those two lands in the second.
unsigned NFS_THISCALL Slot_7a7030(void* self) {
    const unsigned outer = Global<unsigned>(NFS_AT(data_00905ED8)) - 0x501u;
    if (outer > 5u) {
        return 0x53u;
    }
    if (outer == 0u) {
        return 0x53u;
    }
    if (outer == 1u) {
        return 0x5bu;
    }
    if (outer == 4u) {
        return 0x73u;
    }
    if (outer == 5u) {
        return 0x7bu;
    }
    const unsigned inner = At<unsigned>(self, 0x148) - 0x601u;
    if (outer == 2u && inner <= 5u) {
        return 0x63u + inner;
    }
    if (inner <= 5u) {
        return 0x6bu + inner;
    }
    return 0x73u;
}

namespace {

// ---------------------------------------------------------- message handlers
//
// All five end in `ret 0x10`: four stack arguments and `this` in ecx. None of
// them is declared to answer anything -- every path either tail-calls a
// procedure or falls off the end, and what the original leaves in eax on such
// a path is the leftovers of its own work; no caller reads it.

using PostFn = void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned);

inline void Post(unsigned token, unsigned first = 0u, unsigned second = 0u,
                 unsigned third = 0u) {
    ::nfs::frontend::ScreenPackageStack::SwitchAs<PostFn>(Global<void*>(NFS_AT(publishedFrontendController)), token,
                                           first, second, third);
}

inline void* Find(unsigned key) {
    return ::nfs::CodeAt<void*(const void*)>(0x00591e90u)(
        ::nfs::OpaqueAt<const void>(key));
}

}  // namespace


// 0x007A7380. The record answered by 0x0056ECC0 is used as it stands unless
// its byte at +0x10 is 0xFF, in which case the word at its base names the
// record that stands in for it.
void NFS_THISCALL Handle_7a7380(void* self, unsigned message, unsigned first,
                                unsigned second, unsigned third) {
    static_cast<void>(first);
    static_cast<void>(second);
    static_cast<void>(third);
    if (message != 0x0c407210u && message != 0x406415e3u) {
        return;
    }
    const int index = At<int>(self, 0x18);
    if (index == -1) {
        At<unsigned>(Settings(), 0x12c) |= 0x20u;
        Post(NFS_AT(rdata_0089D998));
        return;
    }
    void* const table =
        static_cast<unsigned char*>(At<void*>(Settings(), 0x10)) + 0x414;
    void* record = ::nfs::frontend::FindRecord_56ecc0(
        table, static_cast<unsigned>(index));
    if (record == nullptr) {
        return;
    }
    if (At<unsigned char>(record, 0x10) == 0xffu) {
        record = ::nfs::frontend::FEPlayerCarDB::CreateCustomCar(static_cast<::nfs::frontend::FEPlayerCarDB*>(table), At<unsigned>(record, 0x00));
    }
    ::nfs::sweep22::RememberReturn_589d60(
        ::nfs::OpaqueAt<void>(1u), reinterpret_cast<unsigned>(record));
}

// 0x007BA130.
void NFS_THISCALL Handle_7ba130(void* self, unsigned message, unsigned first,
                                unsigned second, unsigned third) {
    static_cast<void>(first);
    static_cast<void>(second);
    static_cast<void>(third);
    if (message > 0xc98356bau) {
        if (message == 0xd0678849u) {
            static_cast<frontend::GarageMainScreen*>(self)->DrainInputAxes();
        }
        return;
    }
    if (message == 0xc98356bau) {
        static_cast<frontend::GarageMainScreen*>(self)->SeedInputAxes();
        frontend::GarageMainScreen::Update(
            static_cast<frontend::GarageMainScreen*>(self), 0xc98356bau);
        return;
    }
    if (message == 0x0ad4bbdcu) {
        void* const owner = At<void*>(self, 0x34);
        At<unsigned>(self, 0x6c) = 1u;
        At<unsigned>(owner, 0x574) = 0u;
        return;
    }
    if (message == 0x18883f75u) {
        At<unsigned>(self, 0x6c) = 0u;
        ::nfs::Named<void NFS_THISCALL(void*, unsigned)>(&::nfs::frontend::Activate_7a9d60)(
            self, message);
    }
}




// ------------------------------------------------------------------- the rest


// 0x007A65C0. Eleven words of 0x00905EA8.. take one of two sets; only the one
// at +0x28 is chosen inside the second set, and by bit 0 of the flags rather
// than by the pair `Deferred` asks about.
void SetTable_7a65c0() {
    if (::nfs::frontend::customization_mode::IsBackRoom() != 0u) {
        Global<unsigned>(NFS_AT(data_00905EA8)) = NFS_AT(rdata_0089FA88);
        Global<unsigned>(NFS_AT(data_00905EAC)) = NFS_AT(rdata_0089FA4C);
        Global<unsigned>(NFS_AT(data_00905EB0)) = NFS_AT(rdata_0089F9D8);
        Global<unsigned>(NFS_AT(data_00905EB4)) = NFS_AT(rdata_0089F8AC);
        Global<unsigned>(NFS_AT(data_00905EB8)) = NFS_AT(rdata_0089F960);
        Global<unsigned>(NFS_AT(data_00905EBC)) = NFS_AT(rdata_0089F934);
        Global<unsigned>(NFS_AT(data_00905EC0)) = NFS_AT(rdata_0089F914);
        Global<unsigned>(NFS_AT(data_00905EC8)) = NFS_AT(rdata_0089F980);
        Global<unsigned>(NFS_AT(data_00905ED0)) = NFS_AT(rdata_0089FA08);
        Global<unsigned>(NFS_AT(data_00905EC4)) = NFS_AT(rdata_0089F9B0);
        Global<unsigned>(NFS_AT(data_00905ECC)) = NFS_AT(rdata_0089F8EC);
        return;
    }
    void* const settings = Settings();
    Global<unsigned>(NFS_AT(data_00905EA8)) = NFS_AT(rdata_0089FAA8);
    Global<unsigned>(NFS_AT(data_00905EAC)) = NFS_AT(rdata_0089FA70);
    Global<unsigned>(NFS_AT(data_00905EB0)) = NFS_AT(rdata_0089F9F4);
    Global<unsigned>(NFS_AT(data_00905EB4)) = NFS_AT(rdata_0089F8D0);
    Global<unsigned>(NFS_AT(data_00905EB8)) = NFS_AT(rdata_0089F974);
    Global<unsigned>(NFS_AT(data_00905EBC)) = NFS_AT(rdata_0089F948);
    Global<unsigned>(NFS_AT(data_00905EC0)) = NFS_AT(rdata_0089F928);
    Global<unsigned>(NFS_AT(data_00905EC8)) = NFS_AT(rdata_0089F99C);
    if ((At<unsigned char>(settings, 0x12c) & 1u) != 0u ||
        Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0u) {
        Global<unsigned>(NFS_AT(data_00905ED0)) = NFS_AT(rdata_0089FA38);
    } else {
        Global<unsigned>(NFS_AT(data_00905ED0)) = NFS_AT(rdata_0089FA24);
    }
    Global<unsigned>(NFS_AT(data_00905EC4)) = NFS_AT(rdata_0089F9C8);
    Global<unsigned>(NFS_AT(data_00905ECC)) = NFS_AT(rdata_0089F904);
}


// 0x007A6C60. Release a pack's texture references before its loaded flag.
void UnLoadCustomHUDPacksAndTextures() {
    char text[64];
    auto& packs = ::nfs::frontend::CustomHudTexturePacks::Instance();
    for (unsigned index = 0; index != packs.kPackCount; ++index) {
        for (auto& texture : packs.textures[index]) {
            unsigned value = texture;
            if (value != 0u) {
                ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(&value, 1);
            }
            texture = 0u;
        }
        if (packs.loaded[index] != 0u) {
            ::nfs::str::Format(text,
                               ::nfs::OpaqueAt<const char>(NFS_AT(rdata_008A15D4)), index);
            ::nfs::file::StreamPackLifetime::ReleaseTexture(text);
        }
        packs.loaded[index] = 0u;
    }
    Global<unsigned char>(NFS_AT(bss_009B9EB0)) = 0u;
}

// 0x007A3140. Two word tables, one per mode; a match answers true.
bool NFS_THISCALL UIQRTrackSelect_IsRaceValidForMike(void* /*self*/, void* subject) {
    const auto& tracks = NFS_OBJ(data_0090612C, .field_0C);
    const auto* const race = static_cast<const ::nfs::race::RaceParameters*>(subject);
    const auto matches = [&](unsigned first, unsigned end) {
        for (unsigned i = first; i != end; ++i) {
            if (::nfs::str::CompareNoCase(static_cast<const char*>(race->EventID()),
                                          static_cast<const char*>(tracks[i])) == 0) {
                return true;
            }
        }
        return false;
    };
    constexpr unsigned firstTrackCount = 2;
    if (::nfs::frontend::ContentMode::Current() == 1u) {
        return matches(firstTrackCount, sizeof(tracks) / sizeof(tracks[0]));
    }
    if (::nfs::frontend::ContentMode::Current() == 2u) {
        return matches(0, firstTrackCount);
    }
    return false;
}

// 0x007A3DF0. The seventy bytes at 0x007A3E78 index a two-entry jump table at
// 0x007A3E70 whose first arm answers true, so a zero byte is the permission
// and everything else -- including a rank out of range -- is a refusal.
bool Allowed_7a3df0(void* subject, unsigned kind) {
    static const unsigned char kBits[70] = {
        0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
        1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1,
        0,
    };
    if (::nfs::frontend::ContentMode::Current() == 1u) {
        return Rank(subject) != 0x3fu;
    }
    if (::nfs::frontend::ContentMode::Current() != 2u) {
        return true;
    }
    const unsigned selector = kind & 0xffffu;
    if (selector == 1u) {
        const unsigned index = Rank(subject) - 5u;
        if (index > 0x45u) {
            return false;
        }
        return kBits[index] == 0u;
    }
    if (selector == 0x10u) {
        return At<unsigned>(subject, 0x00) ==
               ::nfs::str::Hash(::nfs::OpaqueAt<const char>(NFS_AT(rdata_008A1044)));
    }
    return true;
}

// 0x007A3A10. Two announcements of different arity; the long one also stands
// in when the byte at 0x009B9E79 is set, which is why the gate is an `or`.
void NFS_THISCALL Notify_7a3a10(void* self) {
    bool loud = false;
    if (::nfs::frontend::FEImpoundData::CanAdvance(
            static_cast<::nfs::frontend::FEImpoundData*>(static_cast<void*>(
                static_cast<unsigned char*>(At<void*>(self, 0x04)) + 2)))) {
        loud = static_cast<int>(::nfs::frontend::CountMatches_576f10(
                   ::nfs::OpaqueAt<void>(::nfs::frontend::CareerMarkerRecordAddress()), 0x14u, 0u)) > 0;
    }
    if (loud || Global<unsigned char>(NFS_AT(bss_009B9E79)) != 0u) {
        ::nfs::CodeAt<void(void*, const char*, unsigned, unsigned, unsigned,
                               unsigned, unsigned, unsigned, unsigned)>(0x00598dd0u)(At<void*>(self, 0x14),
                         ::nfs::OpaqueAt<const char>(NFS_AT(sharedZeroSentinel)), 3u,
                         0x417b2601u, 0x1a294dadu, 0x8defa48bu, 0xb4edeb6du,
                         1u, 0x0cebda20u);
        return;
    }
    if (static_cast<int>(At<unsigned char>(At<void*>(self, 0x04), 0x02)) <
        Global<int>(NFS_AT(data_008F4314))) {
        return;
    }
    ::nfs::CodeAt<void(void*, const char*, unsigned, unsigned, unsigned,
                           unsigned)>(0x00598a60u)(
        At<void*>(self, 0x14), ::nfs::OpaqueAt<const char>(NFS_AT(sharedZeroSentinel)), 2u,
        0x417b2601u, 0xb4edeb6du, 0xbcae8539u);
}

// 0x007A6160. Three names built from the same index; the first answer is a
// two-way choice made by `neg / sbb / and / add`, which is the pair of words
// 0x00163C76 and its sum with 0x6EA5BEF2.
void NFS_THISCALL Publish_7a6160(void* self, int index, unsigned unused,
                                 unsigned flag) {
    auto* const obj = static_cast<::nfs::frontend::CustomizeShoppingCartScreen*>(self);
    static_cast<void>(unused);
    const unsigned token = (flag != 0u) ? 0x6ebbfb68u : 0x00163c76u;
    void* const first = obj->field_10;
    const unsigned group =
        ::nfs::str::HashFormatted(::nfs::OpaqueAt<const char>(NFS_AT(rdata_008B7358)),
                                  index);
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(static_cast<const char*>(first), group, token, 1u);
    void* const second = obj->field_10;
    const unsigned number =
        ::nfs::str::HashFormatted(::nfs::OpaqueAt<const char>(NFS_AT(rdata_008B7348)),
                                  index);
    ::nfs::frontend::FormatPackageText(second, number, ::nfs::OpaqueAt<const char>(NFS_AT(rdata_0089C2BC, 0x14)),
                     flag);
    void* const third = obj->field_10;
    const unsigned bloom =
        ::nfs::str::HashFormatted(::nfs::OpaqueAt<const char>(NFS_AT(rdata_008B7334, 0x4)),
                                  index);
    ::nfs::frontend::FormatPackageText(third, bloom, ::nfs::OpaqueAt<const char>(NFS_AT(rdata_0089C2BC, 0x14)),
                     flag);
}

}  // namespace nfs::sweep51

NFS_BIND_CODE(0x007a3140, nfs::sweep51::UIQRTrackSelect_IsRaceValidForMike);
NFS_DIAGNOSTIC_CODE(0x007a3140, nfs::sweep51::UIQRTrackSelect_IsRaceValidForMike);
NFS_BIND_CODE(0x007a3df0, nfs::sweep51::Allowed_7a3df0);
NFS_DIAGNOSTIC_CODE(0x007a3df0, nfs::sweep51::Allowed_7a3df0);
NFS_BIND_CODE(0x007a65c0, nfs::sweep51::SetTable_7a65c0);
NFS_DIAGNOSTIC_CODE(0x007a65c0, nfs::sweep51::SetTable_7a65c0);
NFS_BIND_CODE(0x007a6c60, nfs::sweep51::UnLoadCustomHUDPacksAndTextures);
NFS_DIAGNOSTIC_CODE(0x007a6c60, nfs::sweep51::UnLoadCustomHUDPacksAndTextures);
NFS_BIND_CODE(0x007a7030, nfs::sweep51::Slot_7a7030);
NFS_DIAGNOSTIC_CODE(0x007a7030, nfs::sweep51::Slot_7a7030);
NFS_BIND_CODE(0x007a7380, nfs::sweep51::Handle_7a7380);
NFS_DIAGNOSTIC_CODE(0x007a7380, nfs::sweep51::Handle_7a7380);
NFS_BIND_CODE(0x007ac8b0, nfs::sweep51::Announce_7ac8b0);
NFS_DIAGNOSTIC_CODE(0x007ac8b0, nfs::sweep51::Announce_7ac8b0);
NFS_BIND_CODE(0x007acad0, nfs::sweep51::Announce_7acad0);
NFS_DIAGNOSTIC_CODE(0x007acad0, nfs::sweep51::Announce_7acad0);
NFS_BIND_CODE(0x007accb0, nfs::sweep51::Announce_7accb0);
NFS_DIAGNOSTIC_CODE(0x007accb0, nfs::sweep51::Announce_7accb0);
NFS_BIND_CODE(0x007ace50, nfs::sweep51::Announce_7ace50);
NFS_DIAGNOSTIC_CODE(0x007ace50, nfs::sweep51::Announce_7ace50);
NFS_BIND_CODE(0x007ad0f0, nfs::sweep51::Announce_7ad0f0);
NFS_DIAGNOSTIC_CODE(0x007ad0f0, nfs::sweep51::Announce_7ad0f0);
NFS_BIND_CODE(0x007ad310, nfs::sweep51::Announce_7ad310);
NFS_DIAGNOSTIC_CODE(0x007ad310, nfs::sweep51::Announce_7ad310);
NFS_BIND_CODE(0x007ba130, nfs::sweep51::Handle_7ba130);
NFS_DIAGNOSTIC_CODE(0x007ba130, nfs::sweep51::Handle_7ba130);
NFS_BIND_CODE(0x007bcdb0, nfs::sweep51::BindGroup8_7bcdb0);
NFS_DIAGNOSTIC_CODE(0x007bcdb0, nfs::sweep51::BindGroup8_7bcdb0);
NFS_BIND_CODE(0x007a3a10, nfs::sweep51::Notify_7a3a10);
NFS_DIAGNOSTIC_CODE(0x007a3a10, nfs::sweep51::Notify_7a3a10);
NFS_BIND_CODE(0x007a6160, nfs::sweep51::Publish_7a6160);
NFS_DIAGNOSTIC_CODE(0x007a6160, nfs::sweep51::Publish_7a6160);
