#include "game/frontend/screens/ui_date_menu.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/date_entry_widget.h"
#include "game/frontend/legacy/ol_cu_enterbirthday.h"
#include "core/hook.h"
#include "game/frontend/widgets/festring.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned HashUpperUnsigned(const char*);
int Format(char*, const char*, ...);
}
namespace nfs::frontend {
void* SelectByName(const char* package, const void* key);
void NFS_THISCALL ClampDate_573e90(void*, int);
namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
// Preserve the two borrowed words at the accepted package/key boundary.
void* Find(void* package, unsigned key) {
    return SelectByName(static_cast<const char*>(package), reinterpret_cast<const void*>(key));
}
BaseScreen& Base(UIDateMenu* screen) { return *reinterpret_cast<BaseScreen*>(screen); }
}  // namespace

const char* NFS_THISCALL DateEntryWidget::DefaultTitle(void*) {
    return Text(NFS_AT(sharedZeroSentinel));
}

unsigned NFS_THISCALL DateEntryWidget::DefaultYearCeiling(void*) {
    return kDefaultYearCeiling;
}

unsigned NFS_THISCALL OL_CU_EnterBirthday::YearCeiling(void*) {
    return 2000;
}

void UIDateMenu::InitializeDefaults() {
    auto* const fields = static_cast<volatile UIDateMenu*>(this);
    fields->table = NFS_AT(rdata_008A1374, 8);
    fields->dayWidget = nullptr;
    fields->monthWidget = nullptr;
    fields->yearWidget = nullptr;
    fields->day = 31;
    fields->month = 12;
    fields->year = 1980;
    fields->yearCeiling = DateEntryWidget::kDefaultYearCeiling;
}

void UIDateMenu::ResolveDataWidgets(void* package) {
    auto* const fields = static_cast<volatile UIDateMenu*>(this);
    void* const first = Find(package, str::HashUpperUnsigned(Text(NFS_AT(rdata_008A1388))));
    // Native captures the next package before publishing the previous widget.
    package = fields->package;
    fields->dataWidgets[0] = first;
    void* const second = Find(package, str::HashUpperUnsigned(Text(NFS_AT(rdata_008A1374))));
    package = fields->package;
    fields->dataWidgets[1] = second;
    void* const third = Find(package, str::HashUpperUnsigned(Text(NFS_AT(rdata_008A136C))));
    // Both old seats are captured before the third result/selection stores.
    void* const month = fields->dataWidgets[0];
    void* const day = fields->dataWidgets[1];
    fields->dataWidgets[2] = third;
    fields->selectedField = 0;
    fields->monthWidget = month;
    fields->dayWidget = day;
    fields->yearWidget = third;
}

void UIDateMenu::ImportDate(void* setup) {
    auto* const fields = static_cast<volatile UIDateMenu*>(this);
    void* const date = setup != nullptr ? At<void*>(setup, 8) : nullptr;
    fields->dateSource = date;
    if (date == nullptr) return;
    fields->day = At<unsigned>(date, 0x4c);
    fields->month = At<unsigned>(date, 0x50);
    fields->year = At<unsigned short>(date, 0x54);
    using YearFn = unsigned NFS_THISCALL(void*);
    fields->yearCeiling = static_cast<unsigned short>(Slot<YearFn>(date, 0x3c)(date));
    void* const label = Find(fields->package, 0x42adb44cu);
    // The title callback uses the fresh source after the label lookup.
    void* const source = fields->dateSource;
    using TextFn = const char* NFS_THISCALL(void*);
    FEString::Format(label, Slot<TextFn>(source, 0x38)(source));
}

void UIDateMenu::ResolveArrows() {
    auto* const fields = static_cast<volatile UIDateMenu*>(this);
    char name[0x40];
    for (int i = 0; i < 6; ++i) {
        str::Format(name, Text(NFS_AT(rdata_008A1358)), i + 1);
        void* const package = fields->package;
        const unsigned key = str::HashUpperUnsigned(name);
        fields->arrows[i] = Find(package, key);
    }
}

void UIDateMenu::ClampAndPublish() {
    ClampDate_573e90(this, -1);
    *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091D3CC)) = this;
}

struct UIDateMenu::Construction {
    UIDateMenu* screen;
    void* setup;
    volatile bool baseArmed = false;
    static void Build(void* payload) {
        auto& c = *static_cast<Construction*>(payload);
        Base(c.screen).Initialize(c.setup);
        // Own588DDC holds this before the derived state/stores/hash callbacks.
        void* const package = static_cast<volatile UIDateMenu*>(c.screen)->package;
        c.baseArmed = true;
        c.screen->InitializeDefaults();
        c.screen->ResolveDataWidgets(package);
        c.screen->ImportDate(c.setup);
        c.screen->ResolveArrows();
        c.screen->ClampAndPublish();
        c.baseArmed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<Construction*>(payload);
        if (c.baseArmed) {
            c.baseArmed = false;
            Base(c.screen).Destroy();
        }
    }
};

UIDateMenu* NFS_THISCALL UIDateMenu::Construct(UIDateMenu* screen, void* setup) {
    // Capture the public setup value before base callbacks, as native588DCC.
    asm volatile("" : "+r"(setup) :: "memory");
    Construction c{screen, setup};
    platform::RunWithRuntimeCleanup(Construction::Build, Construction::ReleaseUnfinished, &c);
    return screen;
}

struct UIDateMenu::Creation {
    void* const volatile& setup;
    UIDateMenu* volatile storage = nullptr;
    UIDateMenu* result = nullptr;
    volatile bool armed = false;
    static void Build(void* payload) {
        auto& c = *static_cast<Creation*>(payload);
        c.storage = static_cast<UIDateMenu*>(memory::runtime::Allocate(0x70));
        c.armed = true;
        if (c.storage != nullptr) {
            void* const setup = c.setup;
            c.result = Construct(c.storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<Creation*>(payload);
        if (c.armed) {
            c.armed = false;
            memory::runtime::Release(c.storage);
        }
    }
};

UIDateMenu* UIDateMenu::CreateBorrowed(void* const volatile& setup) {
    Creation c{setup};
    platform::RunWithRuntimeCleanup(Creation::Build, Creation::ReleaseUnfinished, &c);
    return c.result;
}
UIDateMenu* UIDateMenu::Create(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&UIDateMenu::CreateBorrowed) : "memory");
}

void NFS_THISCALL UIDateMenu::Destroy(UIDateMenu* screen) {
    static_cast<volatile UIDateMenu*>(screen)->table = NFS_AT(rdata_008A1374, 8);
    *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091D3CC)) = nullptr;
    Base(screen).Destroy();
}
UIDateMenu* UIDateMenu::DeleteFromFlags(UIDateMenu* screen, const volatile unsigned char& flags) {
    Destroy(screen);
    if ((flags & 1u) != 0) memory::runtime::Release(screen);
    return screen;
}
UIDateMenu* NFS_THISCALL UIDateMenu::Delete(UIDateMenu*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&UIDateMenu::DeleteFromFlags) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00588db0, nfs::frontend::UIDateMenu::Construct);
NFS_DIAGNOSTIC_CODE(0x00588db0, nfs::frontend::UIDateMenu::Construct);
NFS_BIND_CODE(0x00589050, nfs::frontend::UIDateMenu::Create);
NFS_DIAGNOSTIC_CODE(0x00589050, nfs::frontend::UIDateMenu::Create);
NFS_BIND_CODE(0x00588f40, nfs::frontend::UIDateMenu::Destroy);
NFS_DIAGNOSTIC_CODE(0x00588f40, nfs::frontend::UIDateMenu::Destroy);
NFS_BIND_CODE(0x00588f20, nfs::frontend::UIDateMenu::Delete);
NFS_DIAGNOSTIC_CODE(0x00588f20, nfs::frontend::UIDateMenu::Delete);

NFS_BIND_CODE(0x00521520, nfs::frontend::DateEntryWidget::DefaultTitle);
NFS_DIAGNOSTIC_CODE(0x00521520, nfs::frontend::DateEntryWidget::DefaultTitle);
NFS_BIND_CODE(0x00521530, nfs::frontend::OL_CU_EnterBirthday::YearCeiling);
NFS_DIAGNOSTIC_CODE(0x00521530, nfs::frontend::OL_CU_EnterBirthday::YearCeiling);
NFS_BIND_CODE(0x00589740, nfs::frontend::DateEntryWidget::DefaultYearCeiling);
NFS_DIAGNOSTIC_CODE(0x00589740, nfs::frontend::DateEntryWidget::DefaultYearCeiling);
