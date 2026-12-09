#include "game/file/bfile_text_output.h"
#include "game/file/bfile.h"
#include "game/string/string.h"
#include "game/memory/formatting/game_text_formatter.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"

namespace nfs::file {
int BFileTextOutput::PrintArguments(volatile unsigned* incoming) {
    BFile* const file = reinterpret_cast<BFile*>(incoming[0]);
    if (file == nullptr) {
        const char* const format = reinterpret_cast<const char*>(incoming[1]);
        auto arguments = reinterpret_cast<va_list>(const_cast<unsigned*>(incoming + 2));
        return memory::GameTextFormatter::PrintConsole(format, arguments);
    }
    char* const buffer = static_cast<char*>(memory::runtime::Allocate(0x2000u));
    // Native65AF3B reads actual S8 only after allocation; varargs remain
    // borrowed at actual S12, including any writes through aliases.
    const char* const format = reinterpret_cast<const char*>(incoming[1]);
    void* const arguments = const_cast<unsigned*>(incoming + 2);
    const int length = str::VSPrintf(buffer, format, arguments);
    file->Write(buffer, static_cast<unsigned>(length));
    // Native has no own cleanup state: a throwing format/write does not free
    // this allocation. Normal release precedes the held formatter EAX return.
    memory::runtime::Release(buffer);
    return length;
}

int BFileTextOutput::PrintListing(const char* name, const char* location, int size) {
    BFile* const file = *reinterpret_cast<BFile* volatile*>(NFS_AT(bss_0092589C));
    // Native65D570 takes (name, location, size), then forwards (name,size,location).
    return Print(file, reinterpret_cast<const char*>(NFS_AT(rdata_008A8DD8)),
                 name, size, location);
}
}  // namespace nfs::file
