#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/frontend/garage/customize_screen.h"
#include "game/frontend/screens/customize_sub_screen.h"

#include "core/original.h"
#include "core/original_data/location.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
unsigned char NFS_THISCALL RowMatches_7a4df0(void*, void*);
void* NFS_THISCALL FindByKey_7aeb90(void*, const void*);
void* NFS_THISCALL RecordAt_56f100(void*, unsigned char);
void* NFS_THISCALL ElementForIndex_56f250(void*, unsigned, unsigned);
}
namespace nfs::leaf {
template <auto G>
void SetGlobalByte(unsigned);
}

namespace nfs::sweep51 {
unsigned NFS_THISCALL Slot_7a6490(void*, unsigned);
unsigned NFS_THISCALL Slot_7a6540(void*, unsigned);
}
namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using ::nfs::sweep51::Slot_7a6490;
using ::nfs::sweep51::Slot_7a6540;
template <class T>
inline volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
inline const volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
inline volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

inline void* Allocate(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

using SinkFn = void NFS_THISCALL(void*, unsigned);
using SlotFn = unsigned NFS_THISCALL(void*);

inline int Bind(void* self, const char* name, unsigned first, unsigned second,
                unsigned id) {
    return static_cast<CustomizeScreen*>(self)->AppendOption(
        reinterpret_cast<unsigned>(name), first, second, id);
}

inline unsigned Rank(void* owner) {
    return FindCarRenderRecordIndex(owner);
}

inline void* Settings() { return Global<void*>(NFS_AT(bss_0091CF90)); }

struct __attribute__((may_alias)) Query {
    unsigned vtable;
    unsigned untouched_04;
    unsigned untouched_08;
    void* handle;
    unsigned key;
    unsigned zero_14;
    unsigned mask_18;
    unsigned char flag_1c;
    unsigned char pad_1d[3];
    unsigned mode_20;
    unsigned zero_24;
    unsigned char flag_28;
    unsigned char pad_29[3];
};

void FillQuery(volatile Query* record, void* handle, unsigned key) {
    record->vtable = NFS_AT(rdata_008B7518);
    record->handle = handle;
    record->key = key;
    record->zero_14 = 0u;
    record->mask_18 = 7u;
    record->flag_1c = 0u;
    record->mode_20 = 1u;
    record->zero_24 = 0u;
    record->flag_28 = 0u;
}

static_assert(sizeof(Query) == 0x2c);
static_assert(offsetof(Query, mode_20) == 0x20);

struct BindStep {
    unsigned name_address;
    unsigned first_when_clear;
    unsigned first_when_set;
    unsigned second;
    unsigned id;
};

void RunBinds(void* self, const BindStep* steps, unsigned count, bool set) {
    for (unsigned i = 0; i < count; ++i) {
        Bind(self, Global<const char*>(steps[i].name_address),
             set ? steps[i].first_when_set : steps[i].first_when_clear,
             steps[i].second, steps[i].id);
    }
}

struct PlainStep { unsigned first; unsigned second; unsigned id; };

struct HolderConstruction {
    Query* query;
    unsigned key;
    unsigned mode;
    void* volatile holder = nullptr;
    volatile bool armed = false;
};

void ReleaseHolder(void* payload) {
    auto& state = *static_cast<HolderConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.holder);
    }
}

void ConstructHolder(void* payload) {
    auto& state = *static_cast<HolderConstruction*>(payload);
    state.holder = Allocate(0x5cu);
    void* const holder = state.holder;
    state.armed = true;
    if (holder != nullptr) {
        static_cast<IconPanelItem*>(holder)->Initialize(state.key,
            reinterpret_cast<void*>(0x60a662f5u), nullptr);
        At<Word>(holder, 0x4c) = NFS_AT(sharedZeroSentinel);
        At<Word>(holder, 0x54) = 1u;
        At<Word>(holder, 0x50) = state.mode;
        At<Word>(holder, 0) = NFS_AT(rdata_008B7518, 0x4c);
        At<void*>(holder, 0x58) = state.query;
        At<unsigned char>(holder, 0x45) = 1u;
    }
    state.armed = false;
}

void* MakeStockOption(Query* query, unsigned key, unsigned mode) {
    HolderConstruction state{query, key, mode};
    ::nfs::platform::RunWithRuntimeCleanup(ConstructHolder, ReleaseHolder, &state);
    return state.holder;
}

}  // namespace

void CustomizeSubScreen::FlushSelection(unsigned argument) {
    auto* const inherited = static_cast<volatile IconScrollerMenu*>(&menu);
    if (inherited->active != 0u) {
        inherited->scroller.suspended = 0u;
        inherited->selectionPending = 1u;
        inherited->selectionRestored = 0u;
        inherited->selectionWord = 0u;
    }
    void* const owned = &menu.scroller;
    void* const* const vtable = *reinterpret_cast<void* const* const*>(owned);
    reinterpret_cast<SinkFn*>(vtable[16])(owned, argument);
}

bool CustomizeSubScreen::FinishAgainst(unsigned marker) {
    const unsigned state = initialSelection;
    const bool matched = (state == marker);
    FlushSelection(matched ? 1u : (state & 0xffff00ffu));
    return matched;
}

void CustomizeSubScreen::FinishWithFallback(unsigned marker) {
    const unsigned state = initialSelection;
    unsigned argument;
    if (state == marker) {
        argument = secondSelectionWord;
        if (argument == 0u) {
            const unsigned secondary = firstSelectionWord;
            // This native branch calls the external tail; the inline arm has a different store order.
            ::nfs::CodeAt<SinkFn>(0x0050e7f0u)(this, secondary != 0u ? secondary : 1u);
            return;
        }
    } else {
        argument = state & 0xffff00ffu;
    }
    auto* const inherited = static_cast<volatile IconScrollerMenu*>(&menu);
    if (inherited->active != 0u) {
        inherited->selectionWord = 0u;
        inherited->scroller.suspended = 0u;
        inherited->selectionPending = 1u;
        inherited->selectionRestored = 0u;
    }
    void* const owned = &menu.scroller;
    void* const table = At<void*>(owned, 0);
    At<SinkFn*>(table, 0x40)(owned, argument);
}

void CustomizeSubScreen::BuildCategory801() {
    void* const self = this;
    const bool first = ::nfs::frontend::customization_mode::IsBackRoom() != 0u;
    captionHash = (first ? 0x57ca8ccdu : 0u) + 0x055dce1au;
    ::nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(bss_0091D3D2)>(1u);
    returnPackage = Global<const char*>(NFS_AT(data_00905EA4));

    static const BindStep kSteps[5] = {
        {NFS_AT(data_00905EB0), 0x028c24f6u, 0xaf393dbau, 0x6134c218u, 0x101u},
        {NFS_AT(data_00905ECC), 0xbb034ea6u, 0xc51a4f62u, 0x94e73021u, 0x102u},
        {NFS_AT(data_00905EAC), 0x0294d2a3u, 0xc19491ccu, 0xf868eb0bu, 0x103u},
        {NFS_AT(data_00905EB0), 0x028f7092u, 0xf375276eu, 0x04d4a88du, 0x104u},
        {NFS_AT(data_00905EB0), 0x79165861u, 0x25a4375eu, 0x61e8f83cu, 0x105u},
    };
    RunBinds(self, kSteps, 5u, ::nfs::frontend::customization_mode::IsBackRoom() != 0u);

    FlushSelection(initialSelection & 0xffff00ffu);
}

void CustomizeSubScreen::BuildCategory802() {
    void* const self = this;
    const bool first = ::nfs::frontend::customization_mode::IsBackRoom() != 0u;
    captionHash = (first ? 0x04e6328du : 0u) + 0xbaef8282u;
    returnPackage = Global<const char*>(NFS_AT(data_00905EA4));
    ::nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(bss_0091D3D1)>(1u);

    const bool set = ::nfs::frontend::customization_mode::IsBackRoom() != 0u;
    static const BindStep kSteps[6] = {
        {NFS_AT(data_00905EB4), 0xc15c94e6u, 0x4f424e0fu, 0x9853d9a6u, 0x201u},
        {NFS_AT(data_00905EB4), 0x01a29ffau, 0xd142d3e3u, 0x29aa74bau, 0x202u},
        {NFS_AT(data_00905EB4), 0x178475e7u, 0x00190eb6u, 0x6e101aa7u, 0x203u},
        {NFS_AT(data_00905EB4), 0x9701bde4u, 0x6fea04c8u, 0x4ce19aa4u, 0x204u},
        {NFS_AT(data_00905EB4), 0x06e8e477u, 0x7373f1efu, 0x05aa9137u, 0x205u},
        {NFS_AT(data_00905EB4), 0xbaa23a28u, 0x4887f351u, 0x91997ee8u, 0x206u},
    };
    RunBinds(self, kSteps, 6u, set);

    const bool extra =
        ::nfs::CodeAt<unsigned char NFS_THISCALL(void*)>(0x007afae0u)(
            reinterpret_cast<void*>(NFS_AT(carCustomizationStorage))) != 0u;
    unsigned first_word;
    unsigned second_word;
    if (set) {
        first_word = extra ? 0x12fe30a5u : 0x630071e4u;
    } else {
        first_word = extra ? 0x06ef789cu : 0x93603dfbu;
    }
    second_word = extra ? 0x05b1255cu : 0xbb6812bbu;
    Bind(self, Global<const char*>(NFS_AT(data_00905EB4)), first_word, second_word, 0x207u);

    FlushSelection(initialSelection & 0xffff00ffu);
}

void CustomizeSubScreen::BuildCategory803() {
    void* const self = this;
    const bool first = ::nfs::frontend::customization_mode::IsBackRoom() != 0u;
    captionHash = (first ? 0x511c266du : 0u) + 0xbfa7d7c4u;
    returnPackage = Global<const char*>(NFS_AT(data_00905EA4));

    const bool set = ::nfs::frontend::customization_mode::IsBackRoom() != 0u;
    const char* const shared = Global<const char*>(NFS_AT(data_00905EBC));
    if (!set) {
        Bind(self, shared, 0xa3b76154u, 0x055da70cu, 0x301u);
        Bind(self, Global<const char*>(NFS_AT(data_00905EAC)), 0x55778e5au, 0xbfa52c55u, 0x302u);
        if (Rank(NFS_OBJ(carCustomizationStorage, .manager.field_4)) != 0x29u) {
            Bind(self, Global<const char*>(NFS_AT(data_00905EBC)), 0xd223f84au, 0xe126ff53u, 0x303u);
        }
        Bind(self, Global<const char*>(NFS_AT(data_00905EB0)), 0x3f23165cu, 0xd32729a6u, 0x304u);
        Bind(self, Global<const char*>(NFS_AT(data_00905EAC)), 0xda1dae54u, 0x955980bcu, 0x305u);
        Bind(self, reinterpret_cast<const char*>(NFS_AT(rdata_0089F954)), 0x45a1c644u, 0x6857e5acu, 0x306u);
        Bind(self, Global<const char*>(NFS_AT(data_00905EC4)), 0x028f88bcu, 0x78980a6bu, 0x307u);
    } else {
        Bind(self, shared, 0x0db89e17u, 0x055da70cu, 0x301u);
        Bind(self, Global<const char*>(NFS_AT(data_00905EAC)), 0xd35f04c0u, 0xbfa52c55u, 0x302u);
        Bind(self, Global<const char*>(NFS_AT(data_00905EAC)), 0xa9135927u, 0x955980bcu, 0x305u);
        Bind(self, Global<const char*>(NFS_AT(data_00905EC4)), 0x8ba602fcu, 0x78980a6bu, 0x307u);
    }

    FlushSelection(initialSelection & 0xffff00ffu);
}

void CustomizeSubScreen::BuildCategory302() {
    void* const self = this;
    captionHash = 0xda129752u;
    returnPackage = Global<const char*>(NFS_AT(data_00905EA8));

    Query* const record = static_cast<Query*>(Allocate(0x2cu));
    if (record != nullptr) {
        FillQuery(record, nullptr, 0x4du);
    }
    if (::nfs::Named<unsigned char NFS_THISCALL(void*, void*)>(&::nfs::frontend::RowMatches_7a4df0)(
            reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)), record) != 0u) {
        At<Word>(::nfs::Opaque(static_cast<void*>(record)), 0x20) = 0x10u;
    }
    void* const holder = MakeStockOption(record, 0x21f3d114u, 0x04010401u);
    menu.AppendOption(holder);

    static const PlainStep kSteps[8] = {
        {0xf8148554u, 0xd9228fc6u, 0x402u}, {0x192d84dau, 0x1e8d885fu, 0x403u},
        {0xf7352706u, 0x1c619fd8u, 0x404u}, {0x1223cc89u, 0x9c1b8935u, 0x405u},
        {0xbc44bbcbu, 0x7956f7b0u, 0x406u}, {0x694ca0cau, 0x2d5bff0fu, 0x407u},
        {0x1b3a8dd3u, 0x209a9158u, 0x408u}, {0x1ba508fcu, 0xcd057d21u, 0x409u},
    };
    for (const PlainStep& step : kSteps) {
        Bind(self, Global<const char*>(NFS_AT(data_00905EB0)), step.first, step.second, step.id);
    }

    Query probe;
    FillQuery(&probe, nullptr, 0x4du);
    void* const found =
        ::nfs::frontend::FindByKey_7aeb90(reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)), &probe);
    if (found != nullptr) {
        void* const owner = At<void*>(found, 0x0c);
        if (owner != nullptr) {
            void* const target = At<void*>(owner, 0x0c);
            if (target != nullptr) {
                secondSelectionWord =
                    Slot_7a6540(self, At<unsigned char>(target, 0x05) & 0x1fu);
            } else {
                secondSelectionWord = 1u;
            }
        }
    }
    void* const table =
        static_cast<unsigned char*>(At<void*>(Settings(), 0x10)) + 0x414;
    const unsigned char kind = At<unsigned char>(NFS_OBJ(carCustomizationStorage, .manager.field_4), 0x10);
    void* const bucket = ::nfs::frontend::RecordAt_56f100(table, kind);
    const unsigned rank = Rank(NFS_OBJ(carCustomizationStorage, .manager.field_4));
    void* const element =
        ::nfs::frontend::ElementForIndex_56f250(bucket, rank, 0x4du);
    if (element != nullptr) {
        firstSelectionWord =
            Slot_7a6540(self, At<unsigned char>(element, 0x05) & 0x1fu);
    } else {
        firstSelectionWord = 1u;
    }

    FinishWithFallback(0x803u);
    const unsigned state = initialSelection;
    if (state >= 0x401u && state <= 0x409u) {
        initialSelection = 0x803u;
    }
}

void CustomizeSubScreen::BuildCategory305() {
    void* const self = this;
    captionHash = 0x9de6e6e1u;
    returnPackage = Global<const char*>(NFS_AT(data_00905EA8));

    Bind(self, Global<const char*>(NFS_AT(data_00905EB8)), 0x52ded91du, 0x301dedd3u, 0x501u);
    Bind(self, Global<const char*>(NFS_AT(data_00905EB8)), 0xac7937b4u, 0x48e6ca49u, 0x502u);
    Bind(self, Global<const char*>(NFS_AT(data_00905EAC)), 0xda88b711u, 0x34367c86u, 0x503u);
    Bind(self, Global<const char*>(NFS_AT(data_00905EAC)), 0xc9a967c4u, 0xddf80259u, 0x504u);
    Bind(self, Global<const char*>(NFS_AT(data_00905EB8)), 0x2c710c4du, 0x8a7697d6u, 0x505u);
    Bind(self, Global<const char*>(NFS_AT(data_00905EB8)), 0xffa7d360u, 0xb1f9b0c9u, 0x506u);

    FinishAgainst(0x803u);
    const unsigned state = initialSelection;
    if (state >= 0x501u && state <= 0x506u) {
        initialSelection = 0x803u;
    }
}

void CustomizeSubScreen::BuildCategory50x() {
    void* const self = this;
    captionHash = 0x74d1887du;
    returnPackage = Global<const char*>(NFS_AT(data_00905EAC));
    const unsigned state = category;
    if (state == 0x503u || state == 0x504u) {
        const unsigned base = (state == 0x503u) ? 0xfe957f48u : 0x2e40eadbu;
        for (unsigned i = 0; i < 6u; ++i) {
            Bind(self, Global<const char*>(NFS_AT(data_00905EB8)), base + i, 0x7d212cfau + i,
                 0x601u + i);
        }
    }
    if (!FinishAgainst(0x305u)) {
        initialSelection = 0x305u;
    }
}

void CustomizeSubScreen::BuildCategory103() {
    void* const self = this;
    captionHash = 0xe032d89eu;
    returnPackage = Global<const char*>(NFS_AT(data_00905EA8));
    void* const handle =
        ::nfs::CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x007a4b10u)(
            reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)), 0x42u);
    Query* const record = static_cast<Query*>(Allocate(0x2cu));
    if (record != nullptr) {
        FillQuery(record, handle, 0x42u);
    }
    if (::nfs::Named<unsigned char NFS_THISCALL(void*, void*)>(&::nfs::frontend::RowMatches_7a4df0)(
            reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)), record) != 0u) {

        At<Word>(::nfs::Opaque(static_cast<void*>(record)), 0x20) = 0x10u;
    }
    void* const holder = MakeStockOption(record, 0x0f3990b6u, 0x07010701u);
    menu.AppendOption(holder);

    static const PlainStep kSteps[10] = {
        {0xb0da3de4u, 0x56b51a0eu, 0x702u}, {0xf224a729u, 0xf93f2d34u, 0x703u},
        {0xf224ab29u, 0xf93f3134u, 0x704u}, {0x0e38de9eu, 0x460d1369u, 0x705u},
        {0x0ea60b4au, 0x467a4015u, 0x706u}, {0xafc6b9cbu, 0x9bb17a11u, 0x707u},
        {0x27ebd095u, 0xcca3063fu, 0x708u}, {0x6c2fa9dbu, 0xc1bc1a86u, 0x709u},
        {0x36c53e8eu, 0x213085f9u, 0x70au}, {0x36c2d130u, 0x212e5429u, 0x70bu},
    };
    for (const PlainStep& step : kSteps) {
        Bind(self, Global<const char*>(NFS_AT(data_00905EC0)), step.first, step.second, step.id);
    }

    Query probe;
    FillQuery(&probe, nullptr, 0x42u);
    void* const found =
        ::nfs::frontend::FindByKey_7aeb90(reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)), &probe);
    if (found != nullptr) {
        void* const owner = At<void*>(found, 0x0c);
        void* const target = At<void*>(owner, 0x0c);
        secondSelectionWord = Slot_7a6490(self,
            ::nfs::CodeAt<unsigned NFS_THISCALL(void*, unsigned, unsigned)>(0x00747ae0u)(target, 0xebb03e66u, 0u));
    }
    void* const table =
        static_cast<unsigned char*>(At<void*>(Settings(), 0x10)) + 0x414;
    const unsigned char kind = At<unsigned char>(NFS_OBJ(carCustomizationStorage, .manager.field_4), 0x10);
    void* const bucket = ::nfs::frontend::RecordAt_56f100(table, kind);
    const unsigned rank = Rank(NFS_OBJ(carCustomizationStorage, .manager.field_4));
    void* const element =
        ::nfs::frontend::ElementForIndex_56f250(bucket, rank, 0x42u);
    if (element != nullptr) {
        firstSelectionWord = Slot_7a6490(self,
            ::nfs::CodeAt<unsigned NFS_THISCALL(void*, unsigned, unsigned)>(0x00747ae0u)(element, 0xebb03e66u, 0u));
    }

    FinishWithFallback(0x801u);
    const unsigned state = initialSelection;
    if (state >= 0x701u && state <= 0x70bu) {
        initialSelection = 0x801u;
    }
}

void CustomizeSubScreen::BuildCategories() {
    void* const self = this;
    const unsigned state = category;
    if (state > 0x506u) {
        if (state == 0x801u) {
            BuildCategory801();
        } else if (state == 0x802u) {
            BuildCategory802();
        } else if (state == 0x803u) {
            BuildCategory803();
        }
    } else if (state >= 0x501u) {
        BuildCategory50x();
    } else if (state == 0x103u) {
        BuildCategory103();
    } else if (state == 0x302u) {
        BuildCategory302();
    } else if (state == 0x305u) {
        BuildCategory305();
    }
    void* const* const vtable = *reinterpret_cast<void* const* const*>(self);
    reinterpret_cast<SlotFn*>(vtable[3])(self);
}
}  // namespace nfs::frontend
