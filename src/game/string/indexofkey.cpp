#include "game/string/numbers/number_list.h"
#include "core/hook.h"

namespace nfs::string {
long double TextToNumber_5dc0f0(const char* text) {
    return ::nfs::str::numbers::NumberList::ParseScalar(text);
}
} // namespace nfs::string

NFS_BIND_CODE(0x005dc0f0, nfs::string::TextToNumber_5dc0f0);
NFS_DIAGNOSTIC_CODE(0x005dc0f0, nfs::string::TextToNumber_5dc0f0);
