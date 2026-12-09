#include "game/input/diagnostics/configuration_text.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::input {
namespace {

void CopyLowerBody_7f369d(const char* source, char* destination,
                         unsigned capacity) {
    ConfigurationText::CopyLower(source, destination, capacity);
}

}  // namespace

int NFS_FASTCALL CommonPrefix_7f364c(const signed char* first,
                                   const signed char* second) {
    return ConfigurationText::CommonPrefix(first, second);
}

// This existing bridge copies capacity before the subject length scan. Keep
// that port boundary and the void result; native incidental EAX is not exposed.
NFS_TAKE_EDX_EDI_CDECL_R(1, void, CopyLower_7f369d,
                         ([[maybe_unused]] const char* source,
                          [[maybe_unused]] char* destination,
                          [[maybe_unused]] unsigned capacity),
                         CopyLowerBody_7f369d)

char* NextToken_85d930(char* text, const char* separators) {
    const char* const capturedSeparators =
        static_cast<const char* volatile&>(separators);
    return ConfigurationText::NextTokenFromArgument(text, capturedSeparators);
}

}  // namespace nfs::input

NFS_BIND_CODE(0x007f364c, nfs::input::CommonPrefix_7f364c);
NFS_DIAGNOSTIC_CODE(0x007f364c, nfs::input::CommonPrefix_7f364c);
NFS_BIND_CODE(0x007f369d, nfs::input::CopyLower_7f369d);
NFS_DIAGNOSTIC_CODE(0x007f369d, nfs::input::CopyLower_7f369d);
NFS_BIND_CODE(0x0085d930, nfs::input::NextToken_85d930);
NFS_DIAGNOSTIC_CODE(0x0085d930, nfs::input::NextToken_85d930);
