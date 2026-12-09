#include "game/string/formatting/formatter.h"
#include "game/file/streams/wide_output.h"
#include "core/field.h"
#include "core/hook.h"

namespace nfs::str::format {
namespace {
void AddCount(int* written, unsigned amount) {
    unsigned bits;
    __builtin_memcpy(&bits, written, sizeof bits);
    StoreWord(written, 0, bits + amount);
}
bool IsCounting(const file::Stream* stream) {
    return (stream->flag & 0x40) != 0 && stream->base == nullptr;
}
}
void WideStreamTextWriter::Put(unsigned short character, file::Stream* stream, int* written) {
    if (IsCounting(stream)) AddCount(written, 1);
    else if (file::StreamWideOutput::PutUnlocked(character, stream) == 0xffffu)
        StoreWord(written, 0, 0xffffffffu);
    else AddCount(written, 1);
}
void WideStreamTextWriter::Repeat(unsigned short character, int count, file::Stream* stream, int* written) {
    while (count > 0) {
        --count;
        Put(character, stream, written);
        if (*written == -1) break;
    }
}
void WideStreamTextWriter::Write(const unsigned short* text, int count, file::Stream* stream, int* written) {
    if (IsCounting(stream)) {
        AddCount(written, static_cast<unsigned>(count));
        return;
    }
    while (count > 0) {
        --count;
        Put(*text, stream, written);
        ++text;
        if (*written == -1) return;
    }
}
}
NFS_BIND_CODE(0x0085ff80, nfs::str::format::WideStreamTextWriter::Put);
NFS_DIAGNOSTIC_CODE(0x0085ff80, nfs::str::format::WideStreamTextWriter::Put);
NFS_BIND_CODE(0x0085ffe0, nfs::str::format::WideStreamTextWriter::Repeat);
NFS_DIAGNOSTIC_CODE(0x0085ffe0, nfs::str::format::WideStreamTextWriter::Repeat);
NFS_BIND_CODE(0x00860020, nfs::str::format::WideStreamTextWriter::Write);
NFS_DIAGNOSTIC_CODE(0x00860020, nfs::str::format::WideStreamTextWriter::Write);
