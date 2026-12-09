#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/language/package_text.h"

#include <cstdarg>
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/festring.h"
#include "game/string/string.h"

namespace nfs::frontend {
namespace {
// A zero-capacity FE string writes one byte before the text (0x00515D40).
// Keep that byte in the same storage while keeping the text aligned.
constexpr unsigned kPrefixSize = 16;
alignas(16) char packageTextStorage[kPrefixSize + kPackageTextCapacity];

int FormatObjectTextV(const char* name, FEObject* object, const char* format,
                      va_list arguments) {
    if (object == nullptr) return -1;

    constexpr unsigned kString = 2;
    constexpr unsigned kGroup = 5;
    const unsigned kind = object->kind;
    if (kind == kGroup) {
        char* const text = PackageTextBuffer();
        str::VSPrintf(text, format, static_cast<void*>(arguments));
        struct TextVisitor {
            unsigned dispatch;
            const char* text;
        } visitor{NFS_AT(formattedTextVisitorTable), text};
        // Formatting can call into the game. Resolve the package again before
        // visiting its children, as the original 0x0052536c call does.
        ScreenPackageStack::FindCurrentPackage(name)->VisitChildren(object, &visitor);
    } else if (kind == kString) {
        FEString::FormatArguments(static_cast<void*>(arguments), format, object);
    }
    return 0;
}

int FormatPackageTextV(const char* name, unsigned hash, const char* format,
                       va_list arguments) {
    return FormatObjectTextV(name, FEPackage::FindCurrentObjectByHash(name, hash),
                             format, arguments);
}
} // namespace

char* PackageTextBuffer() {
    return packageTextStorage + kPrefixSize;
}

int FormatPackageText(const void* packageName, unsigned objectHash,
                      const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    const int result = FormatPackageTextV(
        static_cast<const char*>(packageName), objectHash, format, arguments);
    va_end(arguments);
    return result;
}

int FormatObjectText(const void* packageName, void* object, const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    const int result = FormatObjectTextV(
        static_cast<const char*>(packageName), static_cast<FEObject*>(object), format, arguments);
    va_end(arguments);
    return result;
}

// The raw entry still serves native packets and assembly callers.
int Printf_5252d0(void* packageName, unsigned objectHash,
                  const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    const int result = FormatPackageTextV(
        static_cast<const char*>(packageName), objectHash, format, arguments);
    va_end(arguments);
    return result;
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x005252d0, nfs::frontend::Printf_5252d0);
NFS_DIAGNOSTIC_CODE(0x005252d0, nfs::frontend::Printf_5252d0);
NFS_BIND_CODE(0x005253b0, nfs::frontend::FormatObjectText);
NFS_DIAGNOSTIC_CODE(0x005253b0, nfs::frontend::FormatObjectText);
