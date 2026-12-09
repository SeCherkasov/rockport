#pragma once

#include <stdarg.h>

namespace nfs::memory {

// Game formatting, including b/z/v/$ extensions. The sink is the established
// sixteen-byte record and arguments is the native 32-bit argument cursor.
class GameTextFormatter final {
public:
    static int Format(void* sink, const char* format, char* arguments);
    static int PrintConsole(const char* format, va_list arguments);
};

}  // namespace nfs::memory
