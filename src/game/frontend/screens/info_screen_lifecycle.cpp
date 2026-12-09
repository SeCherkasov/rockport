#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/info_screen.h"

#include "core/fill.h"
#include "core/hook.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void SelectAttachedByKey_515e90(const char* package, const void* key);
void SetNamedValue_571f30(const char* name, unsigned handler);

namespace {
unsigned InfoTable() { return NFS_AT(rdata_008A0ECC, 0x24); }
struct InfoScreenCreation {
    void* const volatile& setup;
    InfoScreen* volatile storage = nullptr;
    InfoScreen* result = nullptr;
    volatile bool armed = false;
    static void Construct(void* payload) {
        auto& c = *static_cast<InfoScreenCreation*>(payload);
        auto* const storage = static_cast<InfoScreen*>(
            ::nfs::memory::runtime::Allocate(0x15c));
        c.storage = storage;
        c.armed = true; // Native factory credits even a null allocation.
        if (storage != nullptr) {
            void* const setup = c.setup; // Late original public factory S4.
            c.result = InfoScreen::Construct(storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<InfoScreenCreation*>(payload);
        if (c.armed) {
            c.armed = false;
            ::nfs::memory::runtime::Release(c.storage);
        }
    }
};
}  // namespace

InfoScreen* InfoScreen::CreateBorrowed(void* const volatile& setup) {
    InfoScreenCreation c{setup};
    platform::RunWithRuntimeCleanup(InfoScreenCreation::Construct,
                                    InfoScreenCreation::ReleaseUnfinished, &c);
    return c.result;
}

// Native58DA20..58DA7D,94bytes; cdecl1/bareRET/full constructor reply or null.
InfoScreen* InfoScreen::Create(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateBorrowed) : "memory");
}

void InfoScreen::ResetState() {
    auto* const fields = static_cast<volatile InfoScreen*>(this);
    fields->titleKey = 0;
    ::nfs::FillWords(titleText, 0u, 0x40);
    fields->firstLineKey = 0;
    fields->firstAction = nullptr;
    fields->secondLineKey = 0;
    fields->secondAction = nullptr;
    fields->fallbackAction = nullptr;
    fields->currentButton = 0;
    fields->secondActionSelected = 0;
    fields->unk_150 = 0;
    fields->destinationName = nullptr;
}

void InfoScreen::PublishTitleAndButtons() {
    auto* const fields = static_cast<volatile InfoScreen*>(this);
    // Native captures this word after Release, before the following stores.
    const unsigned title = fields->titleKey;
    fields->field_2c = 0;
    fields->secondActionSelected = 0;
    fields->pendingAction = nullptr;
    if (title != 0) {
        const char* const package = fields->base.packageName;
        language::SetObjectTextKey(const_cast<char*>(package), 0x1e2640fau, title);
    } else if (fields->titleText[0] != '\0') {
        const char* const package = fields->base.packageName;
        FormatPackageText(const_cast<char*>(package), 0x1e2640fau, titleText);
    }
    const unsigned first = fields->firstLineKey;
    const char* const firstPackage = fields->base.packageName;
    language::SetObjectTextKey(const_cast<char*>(firstPackage), 0xb8a7c6ccu, first);
    const unsigned second = fields->secondLineKey;
    const char* const secondPackage = fields->base.packageName;
    language::SetObjectTextKey(const_cast<char*>(secondPackage), 0xb8a7c6cdu, second);
    const unsigned button = fields->currentButton;
    const char* const buttonPackage = fields->base.packageName;
    SelectAttachedByKey_515e90(buttonPackage, reinterpret_cast<const void*>(button));
}

struct InfoScreen::Lifetime {
    InfoScreen* self;
    void* setup;
    volatile bool baseArmed = false;
    static void ReleaseBase(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        if (c.baseArmed) {
            c.baseArmed = false;
            c.self->base.Destroy();
        }
    }
    static void Construct(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        c.self->base.Initialize(c.setup);
        static_cast<volatile InfoScreen*>(c.self)->base.table = InfoTable();
        c.self->ResetState();
        void* const source = *reinterpret_cast<void* const volatile*>(
            static_cast<unsigned char*>(c.setup) + 8);
        // Native58D957 arms only after the late setup+8 capture, before REP.
        c.baseArmed = true;
        ::nfs::CopyWords(&c.self->titleKey, source, 0x4a);
        ::nfs::memory::runtime::Release(source);
        c.self->PublishTitleAndButtons();
        c.baseArmed = false;
    }
    static void Destroy(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile InfoScreen*>(c.self);
        fields->base.table = InfoTable();
        const char* const package = fields->base.packageName;
        c.baseArmed = true;
        SetNamedValue_571f30(package, 0);
        c.baseArmed = false;
        c.self->base.Destroy();
    }
};

// Native58D8D0..58D9FE,303bytes; thiscall1/RET4/held self pointer.
InfoScreen* NFS_THISCALL InfoScreen::Construct(InfoScreen* self, void* setup) {
    asm volatile("" : "+r"(setup) :: "memory"); // Native early public S4 capture.
    Lifetime c{self, setup};
    platform::RunWithRuntimeCleanup(Lifetime::Construct, Lifetime::ReleaseBase, &c);
    return self;
}

// Native57D450..57D4A7,88bytes; clear handler under one base cleanup credit.
void NFS_THISCALL InfoScreen::Destroy(InfoScreen* self) {
    Lifetime c{self, nullptr};
    platform::RunWithRuntimeCleanup(Lifetime::Destroy, Lifetime::ReleaseBase, &c);
}

InfoScreen* InfoScreen::DeleteFromFlags(InfoScreen* self,
                                       const volatile unsigned char& flags) {
    Destroy(self);
    if ((flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

// Native58DA00..58DA1D,30bytes; Destroy before late original S4 BYTE/RET4.
InfoScreen* NFS_THISCALL InfoScreen::Delete(InfoScreen*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteFromFlags) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058da20, nfs::frontend::InfoScreen::Create);
NFS_DIAGNOSTIC_CODE(0x0058da20, nfs::frontend::InfoScreen::Create);
NFS_BIND_CODE(0x0058d8d0, nfs::frontend::InfoScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x0058d8d0, nfs::frontend::InfoScreen::Construct);
NFS_BIND_CODE(0x0057d450, nfs::frontend::InfoScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x0057d450, nfs::frontend::InfoScreen::Destroy);
NFS_BIND_CODE(0x0058da00, nfs::frontend::InfoScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0058da00, nfs::frontend::InfoScreen::Delete);
