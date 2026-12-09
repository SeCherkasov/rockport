#pragma once

#include "game/frontend/widgets/option_rows.h"

namespace nfs::frontend {

// The native text-column owner is distinct from the display row (OptionRow).
struct __attribute__((may_alias)) OptionTextDatum {
    unsigned table;
    union {
        OptionRowLink listLink;
        struct { unsigned unk_04; unsigned unk_08; };
    };
    OptionRowLink columns;
    unsigned char enabled;
    unsigned char unk_15[3];

    static OptionTextDatum* Allocate();
    static void AppendColumn(void* datum, const char* text);
    struct Table {
        void (NFS_THISCALL *deleteDatum)(void*, unsigned);
    };
    static_assert(offsetof(Table, deleteDatum) == 0);
};

static_assert(sizeof(OptionTextDatum) == 0x18);
static_assert(offsetof(OptionTextDatum, listLink) == 4);
static_assert(offsetof(OptionTextDatum, columns) == 0xc);
static_assert(offsetof(OptionTextDatum, enabled) == 0x14);
}  // namespace nfs::frontend
