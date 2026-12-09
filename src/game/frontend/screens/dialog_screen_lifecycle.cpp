#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/fedialogscreen.h"
#include "game/frontend/screens/screen_event_post.h"

#include "core/fill.h"
#include "core/hook.h"
#include "game/frontend/screens/base_screen.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL feDialogConfig_feDialogConfig(void* config);

namespace {
unsigned DialogTable() { return NFS_AT(rdata_008A0FBC, 0x24); }
BaseScreen& Base(feDialogScreen* screen) {
    return *reinterpret_cast<BaseScreen*>(screen);
}
struct DialogCreation {
    void* const volatile& setup;
    feDialogScreen* volatile storage = nullptr;
    feDialogScreen* result = nullptr;
    volatile bool armed = false;

    static void Build(void* payload) {
        auto& c = *static_cast<DialogCreation*>(payload);
        auto* const storage = static_cast<feDialogScreen*>(
            ::nfs::memory::runtime::Allocate(0x27c));
        c.storage = storage;
        c.armed = true; // The native allocation credit includes null.
        if (storage != nullptr) {
            void* const setup = c.setup; // Original public S4, after allocation.
            c.result = feDialogScreen::Construct(storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<DialogCreation*>(payload);
        if (c.armed) {
            c.armed = false;
            ::nfs::memory::runtime::Release(c.storage);
        }
    }
};
}  // namespace

feDialogScreen* feDialogScreen::CreateBorrowed(void* const volatile& setup) {
    DialogCreation c{setup};
    platform::RunWithRuntimeCleanup(DialogCreation::Build,
                                    DialogCreation::ReleaseUnfinished, &c);
    return c.result;
}

// Native598330..59838D,94bytes; cdecl1/bareRET/full constructor reply.
feDialogScreen* feDialogScreen::Create(void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %c0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&CreateBorrowed) : "memory");
}

void feDialogScreen::InitializeConfig() {
    feDialogConfig_feDialogConfig(&field_34);
    auto* const fields = static_cast<volatile feDialogScreen*>(this);
    fields->field_274 = 0xff;
    fields->field_278 = 0;
    fields->field_2c = nullptr;
}

void feDialogScreen::CopyConfig(void* setup) {
    // Native reads setup+8 only after config initialization and the three stores.
    const void* const source = *reinterpret_cast<void* const volatile*>(
        static_cast<unsigned char*>(setup) + 8);
    // The config is an opaque 0x240-byte forward copy, including overlap policy.
    ::nfs::CopyWords(&field_34, source, 0x90);
}

void feDialogScreen::PublishConstructionTime() {
    PublishConfiguration(this);
    const unsigned stamp = *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWallClockTicks));
    static_cast<volatile feDialogScreen*>(this)->field_278 = static_cast<int>(stamp);
}

struct feDialogScreen::Lifetime {
    feDialogScreen* self;
    void* setup;
    volatile bool baseArmed = false;
    static void ReleaseBase(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        if (c.baseArmed) {
            c.baseArmed = false;
            Base(c.self).Destroy();
        }
    }
    static void Construct(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        Base(c.self).Initialize(c.setup);
        c.baseArmed = true;
        static_cast<volatile feDialogScreen*>(c.self)->field_0 = DialogTable();
        c.self->InitializeConfig();
        c.self->CopyConfig(c.setup);
        c.self->PublishConstructionTime();
        c.baseArmed = false;
    }
    static void Destroy(void* payload) {
        auto& c = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile feDialogScreen*>(c.self);
        fields->field_0 = DialogTable();
        const unsigned message = reinterpret_cast<unsigned>(fields->field_2c);
        c.baseArmed = true;
        if (message != 0xffffffffu) c.self->QueueResult(message);
        // Normal base destruction is outside its own cleanup credit.
        c.baseArmed = false;
        Base(c.self).Destroy();
    }
};

// Native5982A0..59832D,142bytes; held setup, thiscall1/RET4/full self.
feDialogScreen* NFS_THISCALL feDialogScreen::Construct(feDialogScreen* self, void* setup) {
    // Force the native early public S4 capture before the base callback.
    asm volatile("" : "+r"(setup) :: "memory");
    Lifetime c{self, setup};
    platform::RunWithRuntimeCleanup(Lifetime::Construct, Lifetime::ReleaseBase, &c);
    return self;
}

void feDialogScreen::QueueResult(unsigned message) {
    auto* const fields = static_cast<volatile feDialogScreen*>(this);
    const unsigned result = fields->field_274;
    const unsigned context = fields->field_258;
    void* const stack = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    PostScreenEvent(
        stack, reinterpret_cast<void*>(message),
        reinterpret_cast<const char*>(context), static_cast<int>(result));
}

// Native57F0D0..57F13B,108bytes; message stage owns one base cleanup credit.
void NFS_THISCALL feDialogScreen::Destroy(feDialogScreen* self) {
    Lifetime c{self, nullptr};
    platform::RunWithRuntimeCleanup(Lifetime::Destroy, Lifetime::ReleaseBase, &c);
}

feDialogScreen* feDialogScreen::DeleteFromFlags(feDialogScreen* self,
                                              const volatile unsigned char& flags) {
    Destroy(self);
    if ((flags & 1u) != 0) ::nfs::memory::runtime::Release(self);
    return self;
}

// Native58F700..58F71D,30bytes; late original public S4 BYTE, thiscall1/RET4.
feDialogScreen* NFS_THISCALL feDialogScreen::Delete(feDialogScreen*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 :: "i"(&DeleteFromFlags) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00598330, nfs::frontend::feDialogScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00598330, nfs::frontend::feDialogScreen::Create);
NFS_BIND_CODE(0x005982a0, nfs::frontend::feDialogScreen::Construct);
NFS_DIAGNOSTIC_CODE(0x005982a0, nfs::frontend::feDialogScreen::Construct);
NFS_BIND_CODE(0x0057f0d0, nfs::frontend::feDialogScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x0057f0d0, nfs::frontend::feDialogScreen::Destroy);
NFS_BIND_CODE(0x0058f700, nfs::frontend::feDialogScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0058f700, nfs::frontend::feDialogScreen::Delete);
