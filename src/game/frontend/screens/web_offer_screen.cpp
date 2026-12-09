#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/legacy/class_008b68f0.h"
#include "game/text/locale_tags.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/browser_command.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/init/build_identity.h"
#include "game/frontend/screens/web_offer_screen.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/online/web_offer_return_package.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
unsigned NFS_THISCALL Reply_793980(void*);
}
namespace nfs::frontend {
void NFS_THISCALL Release_78d1d0(void*);

namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using PlainOfferFn = void NFS_THISCALL(void*);
using PushScreenFn = void NFS_THISCALL(void*, void*, unsigned, unsigned, unsigned);

#define OFFER_PUSH(value) "pushl " value "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define OFFER_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
}

struct WebOfferScreen::Lifetime {
    WebOfferScreen* volatile screen;
    const volatile unsigned* setupCell;
    volatile bool baseArmed = false;
    volatile bool offerArmed = false;
};
struct WebOfferScreen::Creation {
    const volatile unsigned* setupCell;
    void* volatile block = nullptr;
    WebOfferScreen* volatile result = nullptr;
    volatile bool armed = false;
};
struct WebOfferScreen::TailDispatch {
    void* volatile object;
    void* volatile target;
    volatile unsigned char routeBits;
};

void WebOfferScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.baseArmed) {
        state.baseArmed = false;
        state.screen->base.Destroy();
    }
}
void WebOfferScreen::ReleaseOffer(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.offerArmed) {
        state.offerArmed = false;
        // The native EH relay at 0x512340 tail-jumps to this destructor.
        Class_008B68F0::DestroyStorage(&state.screen->offer);
    }
}
void WebOfferScreen::ReleaseRemaining(void* payload) {
    // Keep the base credit live even when the offer cleanup itself throws.
    platform::RunWithRuntimeCleanup(ReleaseOffer, ReleaseBase, payload);
    ReleaseBase(payload);
}
void WebOfferScreen::StartOffer(WebOfferScreen* screen) {
    void* volatile heldOffer = &screen->offer;
    struct Descriptor { const char* volatile words[8]; } descriptor;
    static_assert(sizeof(Descriptor) == 0x20);
    using StartFn = unsigned char NFS_THISCALL(void*, void*);
    void* const state = Global<void*>(NFS_AT(bss_0091CF90));
    descriptor.words[0] = ::nfs::frontend::SelectedIdentityStorage(
        static_cast<unsigned char*>(state) + 0x134);
    descriptor.words[1] = ::nfs::init::BuildIdentity::OnlineProductName();
    descriptor.words[2] = ::nfs::init::BuildIdentity::OnlinePlatformName();
    descriptor.words[3] = nfs::text::LocaleTags::Language();
    descriptor.words[4] = nfs::text::LocaleTags::RegionOverrideOrDefault();
    descriptor.words[5] = ::nfs::init::BuildIdentity::SlusCode();
    descriptor.words[6] = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    descriptor.words[7] = BrowserCommandBuffer();
    CodeAt<StartFn>(0x0078d1f0u)(heldOffer, &descriptor);
}
void WebOfferScreen::StopOffer(WebOfferScreen* screen) {
    void* volatile heldOffer = &screen->offer;
    CodeAt<PlainOfferFn>(0x0078de90u)(heldOffer);
    Release_78d1d0(heldOffer);
}
void WebOfferScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile WebOfferScreen*>(screen);
    screen->base.Initialize(reinterpret_cast<void*>(*state.setupCell));
    state.baseArmed = true;
    fields->base.table = NFS_AT(rdata_0089B230, 0x4c);
    using ConstructOfferFn = void* NFS_THISCALL(void*);
    CodeAt<ConstructOfferFn>(0x0078d0f0u)(&screen->offer);
    fields->offer.table = NFS_AT(rdata_0089B230);
    fields->offer.response = 10;
    fields->offer.unk_734 = 0;
    fields->offer.owner = nullptr;
    state.offerArmed = true;
    fields->recipientWord = 0;
    fields->offer.owner = screen;
    using InitialiseOfferFn = void NFS_THISCALL(void*, unsigned);
    CodeAt<InitialiseOfferFn>(0x0078d1b0u)(&screen->offer, 0x40000u);
    StartOffer(screen);
    state.offerArmed = false;
    state.baseArmed = false;
}
WebOfferScreen* WebOfferScreen::InitializeArguments(WebOfferScreen* screen,
                                                   const volatile unsigned* setupCell) {
    Lifetime state{screen, setupCell};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseRemaining, &state);
    return state.screen;
}
WebOfferScreen* NFS_THISCALL WebOfferScreen::Initialize(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" OFFER_PUSH("%%eax") OFFER_PUSH("%%ecx")
        "call %P[entry]\n\t" OFFER_ADD("8") "ret $4"
        : : [entry] "i"(&InitializeArguments) : "memory");
}
void WebOfferScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    static_cast<volatile WebOfferScreen*>(screen)->base.table = NFS_AT(rdata_0089B230, 0x4c);
    state.baseArmed = true;
    state.offerArmed = true;
    StopOffer(screen);
    state.offerArmed = false;
    Class_008B68F0::DestroyStorage(&screen->offer);
    state.baseArmed = false;
    screen->base.Destroy();
}
void NFS_THISCALL WebOfferScreen::Destroy(WebOfferScreen* screen) {
    Lifetime state{screen, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseRemaining, &state);
}

bool WebOfferScreen::RouteNotification(WebOfferScreen* screen, volatile unsigned* arguments,
                                        TailDispatch* dispatch) {
    WebOfferScreen* volatile heldScreen = screen;
    dispatch->object = nullptr;
    dispatch->target = nullptr;
    dispatch->routeBits = 0;
    const unsigned message = arguments[0];
    switch (message) {
        case 0xb19ba115u: {
            const unsigned response = arguments[2];
            void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
            arguments[1] = 0;
            arguments[2] = 0;
            arguments[3] = 0;
            arguments[0] = reinterpret_cast<unsigned>(&WebOfferReturnPackage(response != 0)[0]);
            dispatch->object = engine;
            dispatch->target = reinterpret_cast<void*>(&::nfs::frontend::screen_stack_entries::Switch);
            return true;
        }
        case 0xb19b00b5u:
            static_cast<volatile WebOfferScreen*>(heldScreen)->recipientWord = arguments[2];
            return false;
        case 0xc98356bau:
            nfs::net::Reply_793980(&heldScreen->offer);
            return false;
        case 0xd09f00d5u: {
            auto* const target = reinterpret_cast<void*>(
                static_cast<volatile WebOfferScreen*>(heldScreen)->recipientWord);
            if (target == nullptr) return false;
            const unsigned table = Field<unsigned>(target, 0);
            arguments[3] = 0;
            arguments[2] = 0;
            arguments[1] = 0;
            arguments[0] = 0xb19ba115u;
            dispatch->object = target;
            dispatch->target = reinterpret_cast<void*>(table);
            dispatch->routeBits = 2;
            return true;
        }
        case 0xd15c04ecu:
            StopOffer(heldScreen);
            return false;
        case 0xdead900du:
            static_cast<volatile WebOfferScreen*>(heldScreen)->offer.response = arguments[2];
            return false;
        case 0xd15554ecu:
        case 0xd25504ecu:
            return false;
        default:
            if ((message & 0x0eb0ffe0u) == 0x0eb0ffe0u)
                static_cast<volatile WebOfferScreen*>(heldScreen)->offer.response = message & 0xf14f001fu;
    }
    return false;
}
void NFS_THISCALL WebOfferScreen::Notify(WebOfferScreen*, unsigned, unsigned, unsigned, unsigned) {
    // The two forwarding routes rewrite the original four words and then
    // consume the original return address, not a compiler-created call packet.
    // Virtual dispatch holds the table and reads its slot only after the
    // original packet writes and complete removal of this private frame.
    asm volatile("subl $12, %%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "leal 16(%%esp), %%eax\n\tmovl %%esp, %%edx\n\t"
        OFFER_PUSH("%%edx") OFFER_PUSH("%%eax") OFFER_PUSH("%%ecx")
        "call %P[route]\n\t" OFFER_ADD("12")
        "movb %%al, %%dl\n\torb 8(%%esp), %%dl\n\t"
        "movl (%%esp), %%ecx\n\tmovl 4(%%esp), %%eax\n\t" OFFER_ADD("12")
        "testb %%dl, %%dl\n\tjz 1f\n\tcmpb $1, %%dl\n\tje 2f\n\t"
        "jmp *4(%%eax)\n\t2:\n\tjmp *%%eax\n\t1:\n\tret $16"
        : : [route] "i"(&RouteNotification) : "memory");
}

void WebOfferScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.block = ::nfs::memory::runtime::Allocate(0x774u);
    state.armed = true;
    void* const block = state.block;
    if (block != nullptr)
        state.result = Initialize(block, reinterpret_cast<void*>(*state.setupCell));
    state.armed = false;
}
void WebOfferScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.armed) {
        state.armed = false;
        using FreeFn = void(void*, const void*, unsigned);
        ::nfs::memory::runtime::Release(state.block);
    }
}
WebOfferScreen* WebOfferScreen::CreateArguments(const volatile unsigned* setupCell) {
    Creation state{setupCell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
WebOfferScreen* WebOfferScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" OFFER_PUSH("%%eax")
        "call %P[entry]\n\t" OFFER_ADD("4") "ret"
        : : [entry] "i"(&CreateArguments) : "memory");
}
WebOfferScreen* WebOfferScreen::DeleteArguments(WebOfferScreen* screen,
                                               const volatile unsigned char* flagsCell) {
    WebOfferScreen* volatile heldScreen = screen;
    Destroy(heldScreen);
    if ((*flagsCell & 1u) != 0) {
        using FreeFn = void(void*);
        CodeAt<FreeFn>(0x00652b00u)(heldScreen);
    }
    return heldScreen;
}
WebOfferScreen* NFS_THISCALL WebOfferScreen::Delete(WebOfferScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" OFFER_PUSH("%%eax") OFFER_PUSH("%%ecx")
        "call %P[entry]\n\t" OFFER_ADD("8") "ret $4"
        : : [entry] "i"(&DeleteArguments) : "memory");
}
#undef OFFER_ADD
#undef OFFER_PUSH

__attribute__((naked, noipa)) void* NFS_THISCALL Construct_512350(void*, void*) {
    asm volatile("jmp %P0" : : "i"(&WebOfferScreen::Initialize) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL Destroy_512440(void*) {
    asm volatile("jmp %P0" : : "i"(&WebOfferScreen::Destroy) : "memory");
}
}  // namespace nfs::frontend
namespace nfs::sweep18 {
__attribute__((naked, noipa)) void NFS_THISCALL Dispatch_533340(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("jmp %P0" : : "i"(&nfs::frontend::WebOfferScreen::Notify) : "memory");
}
}
NFS_BIND_CODE(0x00512350, nfs::frontend::Construct_512350);
NFS_DIAGNOSTIC_CODE(0x00512350, nfs::frontend::Construct_512350);
NFS_BIND_CODE(0x00512440, nfs::frontend::Destroy_512440);
NFS_DIAGNOSTIC_CODE(0x00512440, nfs::frontend::Destroy_512440);
NFS_BIND_CODE(0x00533340, nfs::sweep18::Dispatch_533340);
NFS_DIAGNOSTIC_CODE(0x00533340, nfs::sweep18::Dispatch_533340);
NFS_BIND_CODE(0x005124c0, nfs::frontend::WebOfferScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x005124c0, nfs::frontend::WebOfferScreen::Delete);
NFS_BIND_CODE(0x00791820, nfs::frontend::WebOfferScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00791820, nfs::frontend::WebOfferScreen::Create);
