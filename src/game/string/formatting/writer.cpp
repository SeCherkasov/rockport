#include "game/file/streams/buffers.h"
#include "game/string/formatting/formatter.h"
#include "core/field.h"
#include "core/hook.h"
namespace nfs::str::format {
void StreamTextWriter::Put(int character, file::Stream* out, int* written) {
    if ((static_cast<unsigned>(out->flag) & 0x40u) != 0u &&
        out->base == nullptr) {
        unsigned bits;
        __builtin_memcpy(&bits, written, sizeof bits);
        ::nfs::StoreWord(written, 0, bits + 1u);
        return;
    }

    const int left = static_cast<int>(static_cast<unsigned>(out->count) - 1u);
    out->count = left;

    int result;
    if (left >= 0) {
        char* const place = out->ptr;
        *place = static_cast<char>(character);
        result = static_cast<int>(
            static_cast<unsigned char>(static_cast<signed char>(character)));
        // The byte may overwrite the stream cursor itself. Reload afterwards.
        __asm__ __volatile__("" : : : "memory");
        const unsigned cursor = reinterpret_cast<unsigned>(out->ptr);
        ::nfs::StoreWord(&out->ptr, 0, cursor + 1u);
    } else {
        result = ::nfs::file::StreamBuffers::WriteByte(static_cast<signed char>(character), out);
    }

    if (result == -1) {
        ::nfs::StoreWord(written, 0, 0xffffffffu);
    } else {
        unsigned bits;
        __builtin_memcpy(&bits, written, sizeof bits);
        ::nfs::StoreWord(written, 0, bits + 1u);
    }
}

void StreamTextWriter::Repeat(char character, int count, file::Stream* stream, int* written) {
    while (count > 0) {
        --count;
        Put(character, stream, written);
        if (*written == -1) break;
    }
}
void StreamTextWriter::Write(const char* text, int count, file::Stream* stream, int* written) {
    if ((stream->flag & 0x40) != 0 && stream->base == nullptr) {
        unsigned bits;
        __builtin_memcpy(&bits, written, sizeof bits);
        StoreWord(written, 0, bits + static_cast<unsigned>(count));
        return;
    }
    for (;;) {
        const int previous = count;
        count = static_cast<int>(static_cast<unsigned>(count) - 1u);
        if (previous <= 0) break;
        Put(*text, stream, written);
        ++text;
        if (*written == -1) return;
    }
}
}  // namespace nfs::str::format
NFS_BIND_CODE(0x007d2160, nfs::str::format::StreamTextWriter::Put);
NFS_DIAGNOSTIC_CODE(0x007d2160, nfs::str::format::StreamTextWriter::Put);
NFS_BIND_CODE(0x007d2200, nfs::str::format::StreamTextWriter::Repeat);
NFS_DIAGNOSTIC_CODE(0x007d2200, nfs::str::format::StreamTextWriter::Repeat);
NFS_BIND_CODE(0x007d2240, nfs::str::format::StreamTextWriter::Write);
NFS_DIAGNOSTIC_CODE(0x007d2240, nfs::str::format::StreamTextWriter::Write);
