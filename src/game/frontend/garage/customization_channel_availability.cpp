#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/map/marker_record_bank.h"
#include "game/frontend/garage/customization_channel_availability.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customization_part_offers.h"
#include "game/frontend/garage/selectable_part_record.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL FieldOrDefault_747ac0(void*, void*, void*);
unsigned NFS_THISCALL CountMatches_576f10(void*, unsigned, unsigned);

namespace {

unsigned AttributeValue(unsigned code) {
    switch (code) {
        case 0x702: return 0x352d08d1u;
        case 0x703: return 0x9136u;
        case 0x704: return 0x9536u;
        case 0x705: return 0x02b77febu;
        case 0x706: return 0x0324ac97u;
        case 0x707: return 0x48e25793u;
        case 0x708: return 0xdd544a02u;
        case 0x709: return 0x648u;
        case 0x70a: return 0x1e6a3bu;
        case 0x70b: return 0x1c386bu;
        default: return 0;
    }
}

unsigned KindValue(unsigned code) {
    const unsigned kind = code - 0x402u;
    return kind <= 7u ? kind : 0u;
}

template <class T>
T Read(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(
        static_cast<const unsigned char*>(base) + offset);
}

SelectablePartRecord* RecordFromLink(void* link) {
    return link == nullptr ? nullptr : reinterpret_cast<SelectablePartRecord*>(
        static_cast<unsigned char*>(link) - 4);
}

// One native EH state protects the local ring from before Gather until the
// normal Destroy call. Clear does not consume that destructor credit.
struct ChannelRequest {
    CarCustomizeManager* owner;
    volatile unsigned* arguments;
    void* links[2];
    unsigned value;
    bool kindChannel;
    bool armed;
    unsigned char answer;

    volatile unsigned char& AnswerCell() {
        return *reinterpret_cast<volatile unsigned char*>(arguments);
    }

    void Gather() {
        const unsigned slot = kindChannel ? 0x4du : 0x42u;
        SelectablePartList* const list = reinterpret_cast<SelectablePartList*>(links);
        owner->CollectSelectableParts(slot, list, value);
    }

    bool Matches(SelectablePartRecord* row) const {
        void* const part = Read<void*>(row, 0xc);
        if (kindChannel) {
            const signed char tag = Read<signed char>(part, 5);
            return (static_cast<unsigned>(static_cast<int>(tag)) & 0x1fu) == value;
        }
        // The accepted 747AE0 twin shares the exact pointer-word signature.
        void* const property = FieldOrDefault_747ac0(
            part, reinterpret_cast<void*>(0xebb03e66u), nullptr);
        return reinterpret_cast<unsigned>(property) == value;
    }

    void Scan() {
        SelectablePartRecord* row = RecordFromLink(
            *static_cast<void* volatile*>(static_cast<void*>(links)));
        auto* const end = reinterpret_cast<SelectablePartRecord*>(
            Opaque(reinterpret_cast<unsigned char*>(links)) - 4);
        if (kindChannel) {
            // 7B62E1: only the BYTE of the true original code word changes.
            AnswerCell() = 1;
        } else {
            // 7B6190: the true code word is reused for the end sentinel.
            arguments[0] = reinterpret_cast<unsigned>(end);
        }
        answer = 1;
        for (;;) {
            SelectablePartRecord* const sentinel = kindChannel ? end :
                reinterpret_cast<SelectablePartRecord*>(arguments[0]);
            if (row == Opaque(sentinel)) {
                return;
            }
            if (Matches(row) && static_cast<unsigned char>(
                    CustomizationPartOffers::SelectionStatus(row, 0)) == 0) {
                if (kindChannel) {
                    AnswerCell() = 0;
                } else {
                    answer = 0;
                }
                return;
            }
            // Both callbacks precede the fresh current link read.
            row = RecordFromLink(Read<void*>(row, 4));
        }
    }

    void ApplyCareerFallback() {
        // 7B61D6/7B6330 read only the original flag BYTE after Clear.
        const unsigned char flag = *reinterpret_cast<volatile unsigned char*>(
            arguments + 1);
        if (flag == 0) {
            return;
        }
        const unsigned char selected = kindChannel ? AnswerCell() : answer;
        if (selected != 0) {
            return;
        }
        // Count returns an unsigned word; native TEST/JLE interprets its bits
        // as signed, so keep that comparison without changing the provider.
        const unsigned countBits = CountMatches_576f10(
            &::nfs::frontend::CareerMarkerRecords(),
            kindChannel ? 0xeu : 0xbu, 0u);
        const int count = __builtin_bit_cast(int, countBits);
        const unsigned char available = count <= 0 ? 1u : 0u;
        if (kindChannel) {
            AnswerCell() = available;
        } else {
            answer = available;
        }
    }

    static void Run(void* data) {
        auto& request = *static_cast<ChannelRequest*>(data);
        request.Gather();
        request.Scan();
        reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(request.links)->Clear();
        request.ApplyCareerFallback();
        request.armed = false;
        reinterpret_cast<::nfs::frontend::SelectablePartList*>(request.links)->Clear();
        // Native kind return reloads the actual BYTE even after Destroy.
        if (request.kindChannel) {
            request.answer = request.AnswerCell();
        }
    }

    static void Unwind(void* data) {
        auto& request = *static_cast<ChannelRequest*>(data);
        if (request.armed) {
            request.armed = false;
            reinterpret_cast<::nfs::frontend::SelectablePartList*>(request.links)->Clear();
        }
    }
};

unsigned char CheckChannel(CarCustomizeManager* owner,
                           volatile unsigned* arguments, bool kindChannel) {
    // Code is held before any callback; subsequent native scratch publications
    // never replace the selected attribute value or kind.
    const unsigned code = arguments[0];
    ChannelRequest request;
    request.owner = owner;
    request.arguments = arguments;
    request.links[0] = request.links;
    request.links[1] = request.links;
    request.value = kindChannel ? KindValue(code) : AttributeValue(code);
    request.kindChannel = kindChannel;
    request.armed = true;
    platform::RunWithRuntimeCleanup(&ChannelRequest::Run,
                                   &ChannelRequest::Unwind, &request);
    return request.answer;
}

}  // namespace

unsigned char CustomizationChannelAvailability::CheckAttribute(
    CarCustomizeManager* owner, int code, unsigned flag) {
    volatile unsigned arguments[2] = {static_cast<unsigned>(code), flag};
    return CheckAttributeIncoming(owner, arguments);
}

unsigned char CustomizationChannelAvailability::CheckKind(
    CarCustomizeManager* owner, int code, unsigned flag) {
    volatile unsigned arguments[2] = {static_cast<unsigned>(code), flag};
    return CheckKindIncoming(owner, arguments);
}

unsigned char CustomizationChannelAvailability::CheckAttributeIncoming(
    CarCustomizeManager* owner, volatile unsigned* arguments) {
    return CheckChannel(owner, arguments, false);
}

unsigned char CustomizationChannelAvailability::CheckKindIncoming(
    CarCustomizeManager* owner, volatile unsigned* arguments) {
    return CheckChannel(owner, arguments, true);
}

}  // namespace nfs::frontend
