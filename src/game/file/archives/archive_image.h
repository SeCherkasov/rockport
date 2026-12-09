#pragma once

namespace nfs::file {
// Non-owning view of the BIGF, compact BIG and Shp on-disk directory formats.
// Entry names and data addresses remain inside the caller-owned image.
class ArchiveImage {
public:
    enum class Kind { Unknown, Compact, Big, VariableOffset };
    explicit ArchiveImage(const void* image) : bytes_(static_cast<const unsigned char*>(image)) {}
    Kind Format() const;
    unsigned DirectoryBytes() const;
    unsigned EntryCount() const;
    int TailTag(unsigned* number, unsigned* value) const;
    unsigned TailNumber() const;
    const char* Find(const char* name, int index, unsigned* offset, unsigned* size) const;
    unsigned Offset(const char* name) const;
    const char* Data(const char* name) const;
    const char* DataAt(unsigned index) const;
    char* CopyEntryName(unsigned index, char* destination) const;
    static unsigned ReadBigEndian(const unsigned char* bytes, int width);
    static unsigned long long ReadBigEndian64(const unsigned char* bytes, int width);
    static int CompareNames(const char* wanted, const char* entry);
private:
    const unsigned char* bytes_;
};
}  // namespace nfs::file
