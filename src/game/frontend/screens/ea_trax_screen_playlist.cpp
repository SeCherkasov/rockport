#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/uieatraxscreen.h"
#include "core/fill.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::str { int FormatIgnoringSize(char*, int, const char*, ...); }
namespace nfs::sweep08 { int NFS_THISCALL FindIndexOf_586cf0(void*, void*); }
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void*);
void NFS_THISCALL StepListPointer_5a5540(void*);
namespace {
void* NodeOf(OptionRowLink* link) {
    return link != nullptr ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(link) - 4u) : nullptr;
}
// 51E0AA leaves the localisation key pending as Format's fourth word.
__attribute__((naked, noinline)) void FormatPlayability(char*, unsigned) {
    asm volatile(
        "pushl %esi\n\tmovl 8(%esp), %esi\n\tpushl 12(%esp)\n\t"
        "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\tpushl %eax\n\tpushl $128\n\tpushl %esi\n\t"
        "call " NFS_ASM_CODE(5332512) "\n\taddl $16, %esp\n\tpopl %esi\n\tret\n\t");
}
}
void UIEATraxScreen::DeliverRefresh(int value) {
    const unsigned hash = HashString(reinterpret_cast<const char*>(NFS_AT(rdata_00899B70)));
    unsigned storage[8];
    using Make = void* NFS_THISCALL(void*, int, int, int, int);
    void* const message = CodeAt<Make>(0x00405da0u)(storage, 1, value, 0, 0);
    *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(message) + 4) = hash;
    Hermes_Message_Deliver(message);
}
void UIEATraxScreen::ChangePlaybackOrder(unsigned message) {
    static_cast<void>(message);
    auto* const settings = static_cast<volatile EATraxSettings*>(CurrentSettings());
    const unsigned char mode = *reinterpret_cast<volatile unsigned char*>(&settings->playbackOrder);
    settings->playbackOrder = mode == 0 ? 1u : 0u;
    RefreshHeader();
    DeliverRefresh();
}
void UIEATraxScreen::ScrollTracks(unsigned message) {
    auto* const list = static_cast<volatile SliderRowList*>(&tracks);
    if (message == 0x72619778u) {
        void* const first = NodeOf(list->data.next);
        if (list->selectedDatum != first) tracks.Previous();
    } else {
        void* const last = NodeOf(list->data.previous);
        if (list->selectedDatum != last) tracks.Next();
    }
}
void UIEATraxScreen::ChangePlayability(unsigned message) {
    auto* const settings = CurrentSettings();
    auto* const fields = static_cast<volatile UIEATraxScreen*>(this);
    const int count = fields->trackCount;
    auto* const row = static_cast<volatile EATraxRow*>(fields->tracks.selectedDatum);
    const unsigned track = row->track;
    volatile EATraxPlaylistRecord* record = nullptr;
    for (int index = 0; index < count; ++index) {
        record = &settings->playlist[index];
        if (record->track == track) break;
    }
    record = Opaque(record);
    int value = record->playability;
    if (message == 0x9120409eu) {
        --value;
        if (value < 0) value = 3;
    } else if (message == 0xb5971bf1u) {
        ++value;
        if (value > 3) value = 0;
    }
    record->playability = static_cast<unsigned char>(value);
    row->playability = static_cast<unsigned char>(value);
    void* const caption = NodeOf(row->text.columns.previous);
    const unsigned key = PlayabilityCaption(record->playability);
    FormatPlayability(reinterpret_cast<char*>(reinterpret_cast<unsigned>(caption) + 0xc), key);
    tracks.RefreshLayout(1);
    DeliverRefresh();
}
void UIEATraxScreen::CommitRowOrder() {
    auto* const records = CurrentSettings()->playlist;
    auto* const fields = static_cast<volatile UIEATraxScreen*>(this);
    auto* row = static_cast<volatile EATraxRow*>(NodeOf(fields->tracks.data.next));
    for (int index = 0; index < fields->trackCount; ++index) {
        static_cast<volatile EATraxPlaylistRecord*>(records)[index].track = row->track;
        static_cast<volatile EATraxPlaylistRecord*>(records)[index].playability = row->playability;
        row = static_cast<volatile EATraxRow*>(NodeOf(row->text.listLink.next));
    }
    DeliverRefresh();
}
unsigned UIEATraxScreen::OptionsUnchangedWord() {
    auto* const settings = static_cast<volatile EATraxSettings*>(CurrentSettings());
    auto* const fields = static_cast<volatile UIEATraxScreen*>(this);
    unsigned bytes = static_cast<unsigned>(fields->trackCount) << 3;
    const void* left = const_cast<const EATraxPlaylistRecord*>(settings->playlist);
    const void* right = fields->originalPlaylist;
    unsigned same;
    // XOR also defines ZF for the zero-byte comparison, as 511233 does.
    asm volatile("xorl %0, %0\n\trepe cmpsb\n\tsete %b0"
        : "=&d"(same), "+S"(left), "+D"(right), "+c"(bytes) : : "cc", "memory");
    const unsigned order = settings->playbackOrder;
    const unsigned saved = fields->originalPlaybackOrder;
    const unsigned result = (same != 0 && order == saved) ? 1u : 0u;
    return (reinterpret_cast<unsigned>(this) & 0xffffff00u) | result;
}
unsigned UIEATraxScreen::RestoreOriginals() {
    auto* const settings = CurrentSettings();
    auto* const fields = static_cast<volatile UIEATraxScreen*>(this);
    const unsigned bytes = static_cast<unsigned>(fields->trackCount) << 3;
    CopyBlock(settings->playlist, fields->originalPlaylist, bytes);
    auto* const again = static_cast<volatile EATraxSettings*>(CurrentSettings());
    const unsigned order = fields->originalPlaybackOrder;
    again->playbackOrder = order;
    return order;
}
void UIEATraxScreen::AdvanceSelectionUnlessReordering() {
    if (static_cast<volatile UIEATraxScreen*>(this)->reordering == 0)
        StepListPointer_5a5540(&tracks);
}
void UIEATraxScreen::RenumberRows() {
    auto* const fields = static_cast<volatile UIEATraxScreen*>(this);
    auto* raw = fields->tracks.data.next;
    int number = 1;
    for (;;) {
        auto* const row = static_cast<volatile EATraxRow*>(NodeOf(raw));
        if (row == NodeOf(fields->tracks.data.previous)) break;
        void* const caption = NodeOf(row->text.columns.next);
        if (caption != nullptr) {
            str::FormatIgnoringSize(static_cast<char*>(caption) + 0xc, 8,
                reinterpret_cast<const char*>(NFS_AT(rdata_0089D368)), number);
            ++number;
        }
        raw = row->text.listLink.next;
    }
}
void UIEATraxScreen::MoveTrack(const volatile unsigned& messageCell) {
    auto* const fields = static_cast<volatile UIEATraxScreen*>(this);
    sweep08::FindIndexOf_586cf0(&tracks, fields->tracks.selectedRow);
    // 52C5E4 reads the original caller word only after FindIndexOf returns.
    const unsigned message = messageCell;
    if (message == 0x72619778u) tracks.MoveSelectedDatum(-1, 1);
    else if (message == 0x911c0a4bu) tracks.MoveSelectedDatum(1, 1);
    RenumberRows();
    tracks.RefreshLayout(1);
    CommitRowOrder();
}
}  // namespace nfs::frontend
