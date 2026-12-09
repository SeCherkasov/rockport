#include "game/script/speedscript.h"
#include "game/string/string.h"
#include "core/hook.h"
#include <stdarg.h>

namespace nfs::script {
namespace {
template<class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
unsigned char* Bytes(void* self, unsigned offset) {
    return static_cast<unsigned char*>(self) + offset;
}
} // namespace

// Read the handler after formatting. It borrows the same object-owned buffer.
void SpeedScript::LogFormat(void* self, const char* format, ...) {
    va_list arguments;
    va_start(arguments, format);
    ::nfs::Named<int(char*, const char*, void*)>(&::nfs::str::VSPrintf)(reinterpret_cast<char*>(Bytes(self, 0x164)),
                                    format, arguments);
    va_end(arguments);

    using Handler = void(char*);
    Handler* const handler = At<Handler*>(self, 0x264);
    if (handler != nullptr) {
        handler(reinterpret_cast<char*>(Bytes(self, 0x164)));
    }
}

} // namespace nfs::script

NFS_BIND_CODE(0x00464720, nfs::script::SpeedScript::LogFormat);
NFS_DIAGNOSTIC_CODE(0x00464720, nfs::script::SpeedScript::LogFormat);
