#include "game/frontend/widgets/festring.h"
#include "game/frontend/text/text_input_field.h"

#include <bit>

#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/text/text_input_tracker.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::str {
char* Concat(char* destination, const char* head, const char* tail);
short* WidenCopy(short* destination, const char* source);
}

namespace nfs::frontend {
void* FindKeyed_585b50(unsigned key);
}

namespace nfs::sweep22 {
long double NFS_THISCALL MeasureRun_586130(
    void* self, const unsigned short* text, unsigned style, unsigned limit,
    unsigned char cut);
}

namespace nfs::frontend {
namespace {
template <class T>
volatile T& WidgetField(void* widget, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        static_cast<unsigned char*>(widget) + offset);
}
}  // namespace

void TextInputField::Redraw(char withCaret) {
    RedrawBorrowed(withCaret);
}

void TextInputField::RedrawBorrowed(const volatile char& withCaret) {
    auto* const fields = static_cast<volatile TextInputField*>(this);
    if (fields->widget == nullptr) {
        return;
    }
    constexpr unsigned room = 0x9c;
    char narrow[room];
    unsigned short wide[room];
    TextInputTracker::Global()->CopyDisplayText(narrow, room);

    if (withCaret != 0) {
        const unsigned next = fields->caretTick + 1u;
        fields->caretTick = next;
        if (std::bit_cast<int>(next) >= 0x5a) {
            fields->caretTick = 0;
        }
        const unsigned current = fields->caretTick;
        const char* const tail = std::bit_cast<int>(current) < 0x2d
            ? reinterpret_cast<const char*>(NFS_AT(rdata_008A1810, 0x18))
            : reinterpret_cast<const char*>(NFS_AT(rdata_0089DFA0));
        ::nfs::str::Concat(narrow, narrow, tail);
    }
    ::nfs::str::WidenCopy(reinterpret_cast<short*>(wide), narrow);

    void* const widget = fields->widget;
    const unsigned fontKey = WidgetField<unsigned>(widget, 0x24);
    void* const font = FindKeyed_585b50(fontKey);
    const int width = WidgetField<int>(widget, 0x74);
    const unsigned style = WidgetField<unsigned>(widget, 0x1c);
    unsigned short* cursor = wide;
    if (*cursor != 0) {
        // The native fit rounds the signed width once through an F32 slot.
        volatile float bound = static_cast<float>(width);
        for (;;) {
            const long double measured = ::nfs::sweep22::MeasureRun_586130(
                font, cursor, style, 0u, 0u);
            if (!(measured > bound)) {
                break;
            }
            ++cursor;
            if (*cursor == 0) {
                break;
            }
        }
    }
    ::nfs::frontend::FEString::PublishWide(fields->widget, cursor);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
void TextInputField::RedrawArguments(TextInputField* self, const volatile char* withCaret) {
    self->RedrawBorrowed(*withCaret);
}
void NFS_THISCALL TextInputField::RedrawStorage(TextInputField*, char) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4\n\t"
        :: [body] "i"(&TextInputField::RedrawArguments) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058fb00, nfs::frontend::TextInputField::RedrawStorage);
NFS_DIAGNOSTIC_CODE(0x0058fb00, nfs::frontend::TextInputField::RedrawStorage);
