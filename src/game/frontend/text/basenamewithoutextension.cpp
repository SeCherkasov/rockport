#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::frontend {

// 0x00516300. The base name without its extension. The source arrives in esi
// and the destination in eax, so the body stands behind a thunk. The backward
// scan for the dot starts on the terminator and never reaches index zero --
// a name that is nothing but a dot keeps it.
void BaseNameWithoutExtension_516300Body(const char* text, char* out) {
    int length = 0;
    int afterSeparator = 0;
    if (text[0] != '\0') {
        do {
            const int letter = static_cast<signed char>(text[length]);
            ++length;
            if (letter == '\\' || letter == '/') { afterSeparator = length; }
        } while (text[length] != '\0');
    }
    int stop = length;
    if (length != 0) {
        int index = length;
        do {
            if (text[index] == '.') {
                stop = index;
                break;
            }
            --index;
        } while (index != 0);
    }
    if (afterSeparator < stop) {
        int index = afterSeparator;
        do {
            out[index - afterSeparator] = text[index];
            ++index;
        } while (index < stop);
        out[stop - afterSeparator] = '\0';
    } else {
        out[0] = '\0';
    }
}

// The original reads the destination out of eax at 0x00516344 and writes eax
// nowhere; its only caller carries the same pointer through the call and
// pushes it at 0x0051647C. Found by `make regs`.
NFS_TAKE_ESI_KEEP_EAX_CDECL(0, BaseNameWithoutExtension_516300, (void),
                            BaseNameWithoutExtension_516300Body)

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00516300, nfs::frontend::BaseNameWithoutExtension_516300);
NFS_DIAGNOSTIC_CODE(0x00516300, nfs::frontend::BaseNameWithoutExtension_516300);
