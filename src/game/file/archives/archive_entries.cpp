#include "game/file/archives/archive_directory.h"
#include "game/file/archives/archive_image.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::sweep53 {
int ArchiveKind_7f09c6(const unsigned char* image) { return static_cast<int>(file::ArchiveImage(image).Format()); }
}
namespace nfs::file {
unsigned ReadBigEndian_7f08ff(const unsigned char* bytes, int width) { return ArchiveImage::ReadBigEndian(bytes, width); }
unsigned long long ReadBigEndian64_7f0961(const unsigned char* bytes, int width) {
    return ArchiveImage::ReadBigEndian64(bytes, width);
}
int NFS_REGPARM3 CompareName_7f0996(const char* wanted, unsigned, const char* entry) {
    return ArchiveImage::CompareNames(wanted, entry);
}
unsigned EntrySize_7f0a31(const unsigned char* image) { return ArchiveImage(image).DirectoryBytes(); }
unsigned EntryField_7f0cb9(const unsigned char* image) { return ArchiveImage(image).EntryCount(); }
namespace {
int TailTagEntry(const char* image, unsigned* number, unsigned* value) {
    return ArchiveImage(image).TailTag(number, value);
}
}
NFS_TAKE_EAX_EDI_CDECL_R(1, int, TailTag_7f0a70, ([[maybe_unused]] unsigned* value), TailTagEntry)
unsigned TailNumber_7f0b07(const char* image) { return ArchiveImage(image).TailNumber(); }
const char* FindEntry_7f0b24(const char* image, const char* name, int index, unsigned* offset, unsigned* size) {
    return ArchiveImage(image).Find(name, index, offset, size);
}
const char* FindEntry_7f0d2e(const char* image, const char* name, int index, unsigned* offset, unsigned* size) {
    return ArchiveImage(image).Find(name, index, offset, size);
}
unsigned EntryOffset_7f0c44(const char* image, const char* name) { return ArchiveImage(image).Offset(name); }
const char* EntryData_7f0c97(const char* image, const char* name) { return ArchiveImage(image).Data(name); }
char* CopyEntryName_7f0cf5(const char* image, unsigned index, char* out) {
    return ArchiveImage(image).CopyEntryName(index, out);
}
int CompareKeys_7f0f08(const unsigned short* left, const unsigned short* right) {
    return ArchiveDirectory::CompareKeys(left, right);
}
}
namespace nfs::dead {
const char* Locate_7f0c6b(const char* image, unsigned key) { return file::ArchiveImage(image).DataAt(key); }
}

NFS_BIND_CODE(0x007f08ff, nfs::file::ReadBigEndian_7f08ff);
NFS_DIAGNOSTIC_CODE(0x007f08ff, nfs::file::ReadBigEndian_7f08ff);

NFS_BIND_CODE(0x007f0961, nfs::file::ReadBigEndian64_7f0961);
NFS_DIAGNOSTIC_CODE(0x007f0961, nfs::file::ReadBigEndian64_7f0961);

NFS_BIND_CODE(0x007f0996, nfs::file::CompareName_7f0996);
NFS_DIAGNOSTIC_CODE(0x007f0996, nfs::file::CompareName_7f0996);

NFS_BIND_CODE(0x007f09c6, nfs::sweep53::ArchiveKind_7f09c6);
NFS_DIAGNOSTIC_CODE(0x007f09c6, nfs::sweep53::ArchiveKind_7f09c6);

NFS_BIND_CODE(0x007f0a31, nfs::file::EntrySize_7f0a31);
NFS_DIAGNOSTIC_CODE(0x007f0a31, nfs::file::EntrySize_7f0a31);

NFS_BIND_CODE(0x007f0cb9, nfs::file::EntryField_7f0cb9);
NFS_DIAGNOSTIC_CODE(0x007f0cb9, nfs::file::EntryField_7f0cb9);

NFS_BIND_CODE(0x007f0a70, nfs::file::TailTag_7f0a70);
NFS_DIAGNOSTIC_CODE(0x007f0a70, nfs::file::TailTag_7f0a70);

NFS_BIND_CODE(0x007f0b07, nfs::file::TailNumber_7f0b07);
NFS_DIAGNOSTIC_CODE(0x007f0b07, nfs::file::TailNumber_7f0b07);

NFS_BIND_CODE(0x007f0b24, nfs::file::FindEntry_7f0b24);
NFS_DIAGNOSTIC_CODE(0x007f0b24, nfs::file::FindEntry_7f0b24);

NFS_BIND_CODE(0x007f0d2e, nfs::file::FindEntry_7f0d2e);
NFS_DIAGNOSTIC_CODE(0x007f0d2e, nfs::file::FindEntry_7f0d2e);

NFS_BIND_CODE(0x007f0c44, nfs::file::EntryOffset_7f0c44);
NFS_DIAGNOSTIC_CODE(0x007f0c44, nfs::file::EntryOffset_7f0c44);

NFS_BIND_CODE(0x007f0d37, nfs::file::EntryOffset_7f0c44);
NFS_DIAGNOSTIC_CODE(0x007f0d37, nfs::file::EntryOffset_7f0c44);

NFS_BIND_CODE(0x007f0c97, nfs::file::EntryData_7f0c97);
NFS_DIAGNOSTIC_CODE(0x007f0c97, nfs::file::EntryData_7f0c97);

NFS_BIND_CODE(0x007f0d5e, nfs::file::EntryData_7f0c97);
NFS_DIAGNOSTIC_CODE(0x007f0d5e, nfs::file::EntryData_7f0c97);

NFS_BIND_CODE(0x007f0cf5, nfs::file::CopyEntryName_7f0cf5);
NFS_DIAGNOSTIC_CODE(0x007f0cf5, nfs::file::CopyEntryName_7f0cf5);

NFS_BIND_CODE(0x007f0dc0, nfs::file::CopyEntryName_7f0cf5);
NFS_DIAGNOSTIC_CODE(0x007f0dc0, nfs::file::CopyEntryName_7f0cf5);

NFS_BIND_CODE(0x007f0f08, nfs::file::CompareKeys_7f0f08);
NFS_DIAGNOSTIC_CODE(0x007f0f08, nfs::file::CompareKeys_7f0f08);

NFS_BIND_CODE(0x007f0c6b, nfs::dead::Locate_7f0c6b);
NFS_DIAGNOSTIC_CODE(0x007f0c6b, nfs::dead::Locate_7f0c6b);

namespace nfs::sweep53 {
unsigned Header_7f0eac(const void* header, int field) {
    const file::ArchiveDirectory directory(const_cast<void*>(header));
    switch (field) {
        case 0: return directory.ActiveSection();
        case 1: return directory.SectionCount();
        case 2: return directory.EntryCount();
        case 3: return directory.HasKeyTable();
        default: return 0;
    }
}
}
namespace nfs::net {
namespace {
int LookupEntry(void* table, unsigned key) { return static_cast<file::ArchiveKeyTable*>(table)->Find(key); }
}
NFS_TAKE_EAX_CDECL_R(1, int, Lookup_7f0f1b, ([[maybe_unused]] unsigned key), LookupEntry)
void* Entry_7f0f48(void* header, int number) { return file::ArchiveDirectory(header).Entry(number); }
}
namespace nfs::file {
void* Entry_7f0f90(void* header, int number) { return ArchiveDirectory(header).Entry(number); }
}
NFS_BIND_CODE(0x007f0eac, nfs::sweep53::Header_7f0eac);
NFS_DIAGNOSTIC_CODE(0x007f0eac, nfs::sweep53::Header_7f0eac);
NFS_BIND_CODE(0x007f0f1b, nfs::net::Lookup_7f0f1b);
NFS_DIAGNOSTIC_CODE(0x007f0f1b, nfs::net::Lookup_7f0f1b);
NFS_BIND_CODE(0x007f0f48, nfs::net::Entry_7f0f48);
NFS_DIAGNOSTIC_CODE(0x007f0f48, nfs::net::Entry_7f0f48);
NFS_BIND_CODE(0x007f0f90, nfs::file::Entry_7f0f90);
NFS_DIAGNOSTIC_CODE(0x007f0f90, nfs::file::Entry_7f0f90);
