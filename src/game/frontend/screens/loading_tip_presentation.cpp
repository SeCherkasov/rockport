#include "game/frontend/engine/frontend_presentation_storage.h"
#include "game/frontend/screens/loading_tip_presentation.h"
#include "game/file/archives/stream_entry_requests.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashFormatted(const char* format, ...); }
namespace nfs::frontend {
void* NFS_THISCALL LiftFileToFront_585820(void* manager, const char* package);
void NFS_THISCALL Setup_57dfa0(void* screen);

namespace {
// Retail 56AE0E reads the candidate masks starting at +8 of the first
// 16-byte descriptor. Retail 56AFC8, 57DFAA and 5A345B share row 16.
constexpr unsigned kFallbackTip = 16;
constexpr unsigned kReservedTip = 27;
LoadingTipDescriptor loadingTips[] = {
    {reinterpret_cast<const char*>(copy::raw::rdata_008A00CC), 0x0000u, 0x0000u, 0x0400u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A00B8), 0x0000u, 0x0000u, 0x0400u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A00A8), 0x0000u, 0x0000u, 0x0400u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A0090), 0xD800u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A0084), 0x2400u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A00B8), 0xE000u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A007C), 0xE200u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A0070), 0x4800u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A005C), 0x1440u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A004C), 0x5540u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A0040), 0x0A80u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A0034), 0x002Au, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A0024), 0x0150u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A000C), 0xA800u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FFF8), 0x5400u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FFE0), 0xE490u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FFCC), 0xE924u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FFC0), 0x1210u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A00A8), 0x5400u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FFA8), 0xC000u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FF94), 0x2A00u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FF84), 0x108Au, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FF78), 0x04A0u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FF60), 0x0096u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FF50), 0x0328u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FF40), 0xE000u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_008A00CC), 0x1F80u, 0x0010u, 0x0200u},
    {reinterpret_cast<const char*>(copy::raw::rdata_0089FF20), 0xFFFFFFFFu, 0xFFFFu, 0x0200u},
};
static_assert(sizeof(loadingTips) == (kReservedTip + 1) * sizeof(LoadingTipDescriptor));

struct Construction {
    LoadingTipPresentation* screen;
    void* heldSubject;
    volatile unsigned* incoming;
    volatile bool baseCredit = false;
};

// Hash's name word stays underneath the five request words. The field and
// actual hash cell are published only after the full request packet exists.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void HashAndRequest(LoadingTipPresentation* screen, const char* heldName,
                    volatile unsigned* hashCell) {
    volatile unsigned frameAnchor = 0;
    asm volatile(
        "pushl %%esi\n\tcall %P[hash]\n\t"
        "pushl $0\n\tpushl $0\n\tpushl %[done]\n\tpushl $1\n\tpushl %%edi\n\t"
        "movl %%eax, 0x2c(%%ebx)\n\tmovl %%eax, (%%edi)\n\t"
        "call %P[request]\n\taddl $24, %%esp"
        : : "b"(screen), "S"(heldName), "D"(hashCell),
            [hash] "i"(&::nfs::str::HashFormatted),
            [done] "i"(&LoadingTipPresentation::OnTextureLoaded),
            [request] "i"(&::nfs::file::StreamEntryRequests::LoadTextures),
            [frame] "m"(frameAnchor)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseCredit) {
        state.baseCredit = false;
        state.screen->base.Destroy();
    }
}

__attribute__((noipa)) LoadingTipPresentation* ConstructBorrowed(
        LoadingTipPresentation* screen, volatile unsigned* incoming) {
    // Native EDI captures subject before BaseScreen::Initialize; later the
    // original incoming word is reused for the image hash, not the subject.
    void* const subject = reinterpret_cast<void*>(*incoming);
    return screen->Initialize(subject, *incoming);
}
}  // namespace

LoadingTipDescriptor* LoadingTipCatalog::ForNumber(int number) {
    const unsigned row = number > 0 && static_cast<unsigned>(number) < kReservedTip
        ? static_cast<unsigned>(number) : kFallbackTip;
    return &loadingTips[row];
}

std::span<const volatile LoadingTipDescriptor> LoadingTipCatalog::Candidates() {
    return loadingTips;
}

void LoadingTipPresentation::SelectTip(int number) {
    static_cast<volatile LoadingTipPresentation*>(this)->tip =
        LoadingTipCatalog::ForNumber(number);
}

void LoadingTipPresentation::PublishLoadingState() {
    auto* const fields = static_cast<volatile LoadingTipPresentation*>(this);
    const auto* const descriptor = static_cast<const volatile LoadingTipDescriptor*>(fields->tip);
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(data_008F3F38)) =
        static_cast<unsigned char>(~(descriptor->flags >> 10) & 1u);
    static_cast<volatile unsigned char&>(LoadingScreenMayAdvance()) = 0;
}

LoadingTipPresentation* LoadingTipPresentation::Initialize(
        void* heldSubject, volatile unsigned& incoming) {
    Construction state{this, heldSubject, &incoming};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        auto* const screen = state.screen;
        auto* const fields = static_cast<volatile LoadingTipPresentation*>(screen);
        screen->base.Initialize(state.heldSubject);
        fields->base.table = NFS_AT(rdata_008A0F64, 0xc);
        fields->animationStartedAt = 0;
        fields->tip = nullptr;
        fields->unk_39 = 0;
        fields->animationStartedAt = 0x7fffffff;
        const int number = *reinterpret_cast<const volatile int*>(
            static_cast<unsigned char*>(state.heldSubject) + 8);
        // Native establishes base credit only after reading the subject key.
        state.baseCredit = true;
        screen->SelectTip(number);
        screen->PublishLoadingState();
        const LoadingTipDescriptor* const selected = fields->tip;
        fields->imageReady = 0;
        if (selected != nullptr) {
            const char* const name = static_cast<const volatile LoadingTipDescriptor*>(selected)->imageName;
            HashAndRequest(screen, name, state.incoming);
        }
        state.baseCredit = false;
    }, ReleaseBase, &state);
    return this;
}

void LoadingTipPresentation::RequestImage() {
    const auto* const descriptor = static_cast<volatile LoadingTipPresentation*>(this)->tip;
    if (descriptor == nullptr)
        return;
    const char* const name = static_cast<const volatile LoadingTipDescriptor*>(descriptor)->imageName;
    volatile unsigned hashCell;
    HashAndRequest(this, name, &hashCell);
}

void LoadingTipPresentation::OnTextureLoaded(void*) {
    // Native completion ignores context and has a plain RET. Its only
    // receiver is freshly discovered through the current package manager.
    void* const manager = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091D21C));
    void* const package = LiftFileToFront_585820(
        manager, reinterpret_cast<const char*>(NFS_AT(rdata_0089F814)));
    if (package == nullptr)
        return;
    void* const screen = *reinterpret_cast<void* volatile*>(
        static_cast<unsigned char*>(package) + 0x1c);
    if (screen != nullptr)
        Setup_57dfa0(screen);
}

__attribute__((naked, noipa)) LoadingTipPresentation* NFS_THISCALL
ConstructLoadingTipPresentation(LoadingTipPresentation*, void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[construct]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [construct] "i"(&ConstructBorrowed) : "memory");
}
void NFS_THISCALL RequestLoadingTipImage(LoadingTipPresentation* screen) {
    screen->RequestImage();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a3400, nfs::frontend::ConstructLoadingTipPresentation);
NFS_DIAGNOSTIC_CODE(0x005a3400, nfs::frontend::ConstructLoadingTipPresentation);
NFS_BIND_CODE(0x00597cb0, nfs::frontend::RequestLoadingTipImage);
NFS_DIAGNOSTIC_CODE(0x00597cb0, nfs::frontend::RequestLoadingTipImage);
NFS_BIND_CODE(0x00597c80, nfs::frontend::LoadingTipPresentation::OnTextureLoaded);
NFS_DIAGNOSTIC_CODE(0x00597c80, nfs::frontend::LoadingTipPresentation::OnTextureLoaded);
