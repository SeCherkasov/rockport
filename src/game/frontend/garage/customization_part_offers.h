#pragma once

#include "game/frontend/garage/selectable_part_record.h"

namespace nfs::frontend {
// Selection and progress checks shared by performance and cosmetic rows.
// The incoming views borrow the original native argument words; the typed
// calls deliberately use a private two-word request.
class CustomizationPartOffers {
public:
    static int SelectionStatus(const SelectablePartRecord* row, unsigned ordinal);
    static int SelectionStatusIncoming(const volatile unsigned* arguments);
    static int ProgressStatus(const SelectablePartRecord* row, unsigned ordinal);
    static int ProgressStatusIncoming(const volatile unsigned* arguments);
};
} // namespace nfs::frontend
