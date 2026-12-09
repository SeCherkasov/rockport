#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/ea_messenger.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
int Compare(const char*, const char*);
}

namespace nfs::frontend {
void ReportCode_513b50(void* screen, int code);
void* NFS_THISCALL FindByName_5b5b70(void* self, const char* name);
}  // namespace nfs::frontend


namespace nfs::frontend {
unsigned FindOrFallback(unsigned key);
void* SingletonAt9b4c08();
void* ShowOneButton_598970(unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, ...);
char* EntryOfContainer_8370c0(void*, int);


}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The localized key remains pending through the seven dialog arguments.
__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
int SubmitSearch(OnlineEAMessenger* screen, unsigned* wanted) {
    int result;
    void* package;
    void* const frame = __builtin_frame_address(0);
    asm volatile("" : : "r"(frame) : "memory");
    asm volatile(
        "mov 16(%%esi), %%edi\n\t"
        "push $0x2f0cfb04\n\tcall %P[text]\n\t"
        "push %%eax\n\tpush $-1\n\tpush $-1\n\tpush $0x1a294dad\n\t"
        "push $1\n\tpush %[empty]\n\tpush %%edi\n\tcall %P[show]\n\t"
        "mov %%eax, 44(%%esi)\n\tcall %P[state]\n\t"
        "mov 248(%%eax), %%eax\n\tpush %%esi\n\t"
        "push $" NFS_ASM_CODE(5524576) "\n\tpush %%ebx\n\tpush %%eax\n\t"
        "call %P[open]\n\tadd $48, %%esp\n\t"
        : "=&a"(result), "=&D"(package)
        : "S"(screen), "b"(wanted), [empty] "i"(&::nfs::copy::raw::sharedZeroSentinel[0]),
          [text] "i"(&FindOrFallback), [show] "i"(&ShowOneButton_598970),
          [state] "i"(&SingletonAt9b4c08), [open] "i"(&net::RequestCompletionSession::OpenForKey)
        : "ecx", "edx", "memory", "cc", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}

__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
void ReadSearchPlayers(char*& first, char*& second) {
    char* held;
    char* last;
    void* const frame = __builtin_frame_address(0);
    asm volatile("" : : "r"(frame) : "memory");
    asm volatile(
        "call %P[state]\n\tmov 248(%%eax), %%eax\n\t"
        "push $0\n\tpush %%eax\n\tcall %P[entry]\n\tmov %%eax, %%esi\n\t"
        "call %P[state]\n\tmov 248(%%eax), %%eax\n\t"
        "push $1\n\tpush %%eax\n\tcall %P[entry]\n\tadd $16, %%esp\n\t"
        : "=&S"(held), "=&a"(last)
        : [state] "i"(&SingletonAt9b4c08), [entry] "i"(&EntryOfContainer_8370c0)
        : "ecx", "edx", "memory", "cc", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    first = held;
    second = last;
}
}  // namespace

__attribute__((noinline, noipa, optimize("no-omit-frame-pointer")))
void ShowMessengerSearchError(const char* package, unsigned key) {
    void* const frame = __builtin_frame_address(0);
    asm volatile("" : : "r"(frame) : "memory");
    asm volatile(
        "push %%edi\n\tcall %P[text]\n\tpush %%eax\n\t"
        "push $-1\n\tpush $-1\n\tpush $0x417b2601\n\tpush $1\n\t"
        "push %[empty]\n\tpush %%esi\n\tcall %P[show]\n\tadd $32, %%esp\n\t"
        :
        : "S"(package), "D"(key), [empty] "i"(&::nfs::copy::raw::sharedZeroSentinel[0]),
          [text] "i"(&FindOrFallback), [show] "i"(&ShowOneButton_598970)
        : "eax", "ecx", "edx", "memory", "cc", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void OnlineEAMessenger::Search(const char* name) {
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);

    using LookupSlotFn = void* NFS_THISCALL(void* self, const char* screen);
    // ret 4
    using BannerFn = void*(void* owner, const char* text, int kind,
                           unsigned first, int second, int third,
                           const char* caption);                 // ret
    using ReportFn = void(void* owner, int handle);              // ret

    unsigned wanted[4];
    wanted[0] = 0;
    wanted[1] = 0;
    wanted[2] = 0;
    wanted[3] = 0;
    char* const text = reinterpret_cast<char*>(wanted);
    // The original Copy can overwrite saved registers after this 16-byte frame.
    for (unsigned i = 0; i + 1u < sizeof(wanted); ++i) {
        const char value = name[i];
        text[i] = value;
        if (value == '\0') { break; }
    }
    text[sizeof(wanted) - 1u] = '\0';

    void* busy;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        busy = FEPackageManager::Current()->FindPackage(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089CBF0)));
    } else {
        busy = ::nfs::Named<LookupSlotFn>(&::nfs::frontend::FindByName_5b5b70)(
            Bytes(At<void*>(NFS_OBJ(publishedFrontendController), 0x00), 0xd8),
            reinterpret_cast<const char*>(NFS_AT(rdata_0089CBF0)));
    }
    if (busy != nullptr) {
        return;
    }

    const int handle = SubmitSearch(this, wanted);
    if (handle != 0) {
        ::nfs::Named<ReportFn>(&::nfs::frontend::ReportCode_513b50)(const_cast<char*>(fields->base.packageName), handle);
    }

}
void OnlineEAMessenger::CompleteSearch(const volatile unsigned* arguments) {
    using ByNameFn = void* NFS_THISCALL(void*, const char*);
    using DropFn = void(void*);
    using ReportFn = void(void*, int);
    using CompareFn = int(const char*, const char*);
    using OpenFn = void NFS_THISCALL(void*, unsigned char*, void*, void*, char);
    auto* const fields = static_cast<volatile OnlineEAMessenger*>(this);

    const char* const unplugged =
        reinterpret_cast<const char*>(NFS_AT(rdata_0089CBF0));  // ControllerUnplugged.fng

    void* up;
    if (Global<int>(NFS_AT(bss_0091D218)) > 0) {
        up = FEPackageManager::Current()->FindPackage(unplugged);
    } else {
        void* const root = At<void*>(NFS_OBJ(publishedFrontendController), 0x0);
        up = ::nfs::Named<ByNameFn>(&::nfs::frontend::FindByName_5b5b70)(
            static_cast<unsigned char*>(root) + 0xd8, unplugged);
    }
    if (up != nullptr) {
        return;
    }

    void* const pending = fields->pendingDialog;
    if (pending != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(pending);
        fields->pendingDialog = nullptr;
    }

    const int code = static_cast<int>(arguments[1]);
    if (code != 0) {
        ::nfs::Named<ReportFn>(&::nfs::frontend::ReportCode_513b50)(const_cast<char*>(fields->base.packageName), code);
        return;
    }

    char* first;
    char* second;
    ReadSearchPlayers(first, second);

    bool ready = first != nullptr;
    if (ready && second == nullptr) {
        void* const expected = ::nfs::frontend::SelectedIdentityStorage(
            static_cast<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00)) + 0x134);
        if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                first, static_cast<const char*>(expected)) == 0) {
            ready = false;
        }
    }

    if (ready) {
        ::nfs::frontend::ScreenPackageStack::PushAs<OpenFn>(
            NFS_OBJ(publishedFrontendController),
            reinterpret_cast<unsigned char*>(NFS_AT(rdata_0089E158)),  // OLX_FindResults
            nullptr, nullptr, 0);
        return;
    }

    const char* const package = fields->base.packageName;
    ShowMessengerSearchError(package, 0x8b207e1au);

}
} // namespace nfs::frontend
