#include "game/save/storage_file_format.h"
#include "game/file/checksums.h"

namespace nfs::save {

void SaveFileHeader::Clear() {
    auto& header = *static_cast<volatile SaveFileHeader*>(this);
    header.magic = 0;
    header.firstBytes = 0;
    header.secondBytes = 0;
    header.fileBytes = 0;
    header.firstChecksum = 0;
    header.secondChecksum = 0;
    header.headerChecksum = 0;
}

void SaveFileHeader::Construct(unsigned first, unsigned second, unsigned total,
                               unsigned firstSum, unsigned secondSum) {
    auto& header = *static_cast<volatile SaveFileHeader*>(this);
    header.firstBytes = static_cast<int>(first);
    header.secondBytes = static_cast<int>(second);
    header.fileBytes = static_cast<int>(total);
    header.firstChecksum = static_cast<int>(firstSum);
    header.secondChecksum = static_cast<int>(secondSum);
    header.magic = kSaveFileMagic;
    header.headerChecksum = 0;
}

// 0x007f73e1 uses the same byte-seeded CRC as the resource directory reader.
std::int32_t SaveFileChecksum(const void* data, std::int32_t length) {
    return file::FileChecksums::Directory(data, length);
}

bool SaveFileHeaderMatches(const SaveFileHeader& header, std::int32_t fileBytes) {
    return header.fileBytes == fileBytes && header.magic == kSaveFileMagic &&
           header.headerChecksum ==
               SaveFileChecksum(&header, offsetof(SaveFileHeader, headerChecksum));
}

}  // namespace nfs::save
