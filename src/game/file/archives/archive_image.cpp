#include "game/runtime/locale/characters.h"
#include "game/file/archives/archive_image.h"
#include "core/fill.h"

namespace nfs::file {
unsigned ArchiveImage::ReadBigEndian(const unsigned char* bytes, int width) {
    if (width < 1 || width > 4) return 0;
    unsigned value = 0;
    for (int index = 0; index < width; ++index) value = (value << 8) | bytes[index];
    return value;
}
unsigned long long ArchiveImage::ReadBigEndian64(const unsigned char* bytes, int width) {
    unsigned long long value = 0;
    for (int index = 0; index < width; ++index) value = (value << 8) | bytes[index];
    return value;
}
ArchiveImage::Kind ArchiveImage::Format() const {
    if (((static_cast<unsigned>(bytes_[0]) << 8) | bytes_[1]) == 0xc0fb) return Kind::Compact;
    if (ReadBigEndian(bytes_, 4) == 0x42494746) return Kind::Big;
    if ((ReadBigEndian(bytes_, 4) & 0xffffff00) == 0x42494700) return Kind::VariableOffset;
    if ((ReadBigEndian(bytes_, 4) & 0xffffff00) == 0x53687000) return Kind::Big;
    return Kind::Unknown;
}
unsigned ArchiveImage::DirectoryBytes() const {
    const Kind kind = Format();
    if (kind == Kind::Compact) return ((static_cast<unsigned>(bytes_[2]) << 8) | bytes_[3]) + 4;
    if (kind == Kind::Big || kind == Kind::VariableOffset) return ReadBigEndian(bytes_ + 0xc, 4);
    return 0;
}
unsigned ArchiveImage::EntryCount() const {
    const Kind kind = Format();
    if (kind == Kind::Compact) return (static_cast<unsigned>(bytes_[4]) << 8) | bytes_[5];
    if (kind == Kind::Big || kind == Kind::VariableOffset) return ReadBigEndian(bytes_ + 8, 4);
    return 0;
}
int ArchiveImage::TailTag(unsigned* number, unsigned* value) const {
    const auto* const tag = reinterpret_cast<const signed char*>(bytes_ + DirectoryBytes() - 8);
    const auto digit = [](signed char value) { return value >= '0' && value <= '9'; };
    if (!((tag[0] >= 'A' && tag[0] <= 'Z') || (tag[0] >= 'a' && tag[0] <= 'z')) ||
        !digit(tag[1]) || !digit(tag[2]) || !digit(tag[3])) return 0;
    if (number != nullptr) *number = static_cast<unsigned>(((tag[1] * 10 + tag[2]) * 10) + tag[3] - 0x14d0);
    if (value != nullptr) *value = ReadBigEndian(reinterpret_cast<const unsigned char*>(tag + 4), 4);
    return 8;
}
unsigned ArchiveImage::TailNumber() const {
    unsigned number = 0;
    TailTag(&number, nullptr);
    return number;
}
int ArchiveImage::CompareNames(const char* wanted, const char* entry) {
    for (;;) {
        const int entryCharacter = ::nfs::runtime::LocaleCharacters::ToLower(static_cast<signed char>(*entry));
        const int wantedCharacter = ::nfs::runtime::LocaleCharacters::ToLower(static_cast<signed char>(*wanted));
        const int difference = entryCharacter - wantedCharacter;
        if (difference != 0 || *entry == 0) return difference;
        ++wanted;
        ++entry;
    }
}
const char* ArchiveImage::Find(const char* name, int index, unsigned* offset, unsigned* size) const {
    const int tail = TailTag(nullptr, nullptr);
    const unsigned char* entry = bytes_ + 0x10;
    const unsigned char* const end = bytes_ - tail + DirectoryBytes();
    int offsetWidth = 4;
    int sizeWidth = 4;
    const Kind kind = Format();
    if (kind == Kind::Compact) {
        offsetWidth = 3;
        sizeWidth = 3;
        entry = bytes_ + 6;
    } else if (kind == Kind::VariableOffset) {
        offsetWidth = static_cast<signed char>(bytes_[3]) - '0';
        sizeWidth = offsetWidth > 4 ? 4 : offsetWidth;
    }
    const int fields = sizeWidth + offsetWidth;
    const char* found = nullptr;
    int ordinal = 0;
    while (entry < end) {
        const char* const text = reinterpret_cast<const char*>(entry + fields);
        if (name != nullptr ? CompareNames(name, text) == 0 : ordinal == index) {
            found = text;
            break;
        }
        entry = reinterpret_cast<const unsigned char*>(text + ::nfs::TextLength(text) + 1);
        if (name == nullptr) ++ordinal;
    }
    if (found == nullptr) {
        if (offset != nullptr) *offset = 0;
        if (size != nullptr) *size = 0;
        return nullptr;
    }
    if (offset != nullptr) *offset = static_cast<unsigned>(ReadBigEndian64(entry, offsetWidth));
    if (size != nullptr) *size = ReadBigEndian(entry + offsetWidth, sizeWidth);
    return found;
}
unsigned ArchiveImage::Offset(const char* name) const {
    unsigned offset = 0;
    if (name != nullptr) Find(name, 0, &offset, nullptr);
    return offset;
}
const char* ArchiveImage::Data(const char* name) const {
    const unsigned offset = Offset(name);
    return offset == 0 ? nullptr : reinterpret_cast<const char*>(bytes_ + offset);
}
const char* ArchiveImage::DataAt(unsigned index) const {
    unsigned offset;
    return Find(nullptr, static_cast<int>(index), &offset, nullptr) == nullptr ? nullptr :
        reinterpret_cast<const char*>(bytes_ + offset);
}
char* ArchiveImage::CopyEntryName(unsigned index, char* destination) const {
    const char* const name = Find(nullptr, static_cast<int>(index), nullptr, nullptr);
    if (name != nullptr) return ::nfs::CopyText(destination, name);
    destination[0] = '\0';
    return nullptr;
}
}  // namespace nfs::file
