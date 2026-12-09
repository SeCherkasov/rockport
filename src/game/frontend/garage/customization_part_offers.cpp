#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/customization_part_offers.h"
#include "game/frontend/garage/customization_state_detail.h"

namespace nfs::frontend {
int Mode_7a4db0();
unsigned char Any_576700(unsigned, int, int, unsigned, unsigned char);
int Match_576800(unsigned char, unsigned, int);
unsigned CodeFor_5768a0(int);
unsigned MapCode_5769c0(unsigned);
}
namespace nfs::sweep22 {
unsigned char AnyRecordCheck_58a8d0(unsigned, unsigned, void*, unsigned, unsigned);
unsigned char AnyGivenCheck_58a960(unsigned, unsigned, int, unsigned, unsigned);
}

namespace nfs::frontend {
namespace {
using namespace customization_state;

// Keep the existing raw state-call boundary: its callers carry the complete
// EAX word to the five-argument checks, although only AL chooses the mode.
unsigned OfferMode() {
    void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
    const unsigned char flags = At<unsigned char>(settings, 0x12C);
    if ((flags & 1u) != 0) {
        return customization_mode::IsBackRoom() != 0 ? 10u : 2u;
    }
    const unsigned freshFlags = At<unsigned>(settings, 0x12C);
    return (freshFlags & 8u) != 0 && (freshFlags & 0x20u) != 0 ? 4u : 1u;
}

int InvertLowByte(unsigned char answer) {
    return answer == 0 ? 1 : 0;
}

unsigned OfferGroup(unsigned code) {
    if (code == 0x53u || code == 0x5Bu) {
        return 0;
    }
    if ((code >= 0x63u && code <= 0x68u) ||
        (code >= 0x6Bu && code <= 0x70u)) {
        return 1;
    }
    if (code == 0x73u || code == 0x7Bu) {
        return 2;
    }
    return 3;
}
} // namespace

int CustomizationPartOffers::SelectionStatus(const SelectablePartRecord* row,
                                             unsigned ordinal) {
    const unsigned arguments[2]{reinterpret_cast<unsigned>(row), ordinal};
    return SelectionStatusIncoming(arguments);
}

int CustomizationPartOffers::SelectionStatusIncoming(const volatile unsigned* arguments) {
    const auto* const row = reinterpret_cast<const volatile SelectablePartRecord*>(arguments[0]);
    if (row->disabled != 0) {
        const unsigned category = row->category;
        const unsigned mode = OfferMode();
        const unsigned char state = customization_mode::IsBackRoom();
        // Native 7A4EA1 reloads the original second formal after both calls.
        const unsigned ordinal = arguments[1];
        return InvertLowByte(sweep22::AnyGivenCheck_58a960(
            mode, category, __builtin_bit_cast(int, ordinal), 0, state));
    }

    const unsigned code = row->code;
    const unsigned group = OfferGroup(code);
    if (group < 3) {
        const unsigned char state = customization_mode::IsBackRoom();
        const unsigned mode = static_cast<unsigned>(Mode_7a4db0());
        return InvertLowByte(Any_576700(mode, 0x2C + static_cast<int>(group) * 2,
            static_cast<int>(group) + 1, 0, state));
    }

    void* const record = row->record;
    const unsigned mode = OfferMode();
    const unsigned char state = customization_mode::IsBackRoom();
    return InvertLowByte(sweep22::AnyRecordCheck_58a8d0(mode, code, record, 0, state));
}

int CustomizationPartOffers::ProgressStatus(const SelectablePartRecord* row,
                                           unsigned ordinal) {
    const unsigned arguments[2]{reinterpret_cast<unsigned>(row), ordinal};
    return ProgressStatusIncoming(arguments);
}

int CustomizationPartOffers::ProgressStatusIncoming(const volatile unsigned* arguments) {
    const auto* const row = reinterpret_cast<const volatile SelectablePartRecord*>(arguments[0]);
    if (row->disabled != 0) {
        const unsigned category = row->category;
        const unsigned index = MapCode_5769c0(category);
        const unsigned mode = OfferMode();
        const unsigned ordinal = arguments[1];
        return Match_576800(static_cast<unsigned char>(mode), index,
            __builtin_bit_cast(int, ordinal));
    }

    void* const record = row->record;
    const unsigned code = row->code;
    // CodeFor reads one formal; the second outgoing word was unused by it.
    const unsigned index = CodeFor_5768a0(__builtin_bit_cast(int, code));
    (void)record;
    // Native 7A5075 captures this field after CodeFor and before OfferMode.
    const unsigned level = row->kind;
    const unsigned mode = OfferMode();
    return Match_576800(static_cast<unsigned char>(mode), index,
        __builtin_bit_cast(int, level));
}
} // namespace nfs::frontend
