#include "game/file/cache/disk_cache.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::file {
bool CacheCopy_7ef205(const char* name, unsigned tag) {
    return DiskFileCache::Copy(name, tag);
}
unsigned char NFS_FASTCALL Cached_7ef0f8(const char* name) {
    return DiskFileCache::Contains(name);
}
bool CacheStore_7ef647(const char* name, const void* data, int size, unsigned tag) {
    return DiskFileCache::Store(name, data, size, tag);
}
int CompareNames_7ef0ef(const void* left, const void* right) {
    return DiskFileCache::CompareNames(static_cast<const char*>(left),
                                       static_cast<const char*>(right));
}
}
namespace nfs::sweep53 {
char* CacheInsert_7eef91(const char* name) {
    return ::nfs::file::DiskFileCache::Insert(name)->name;
}
void CacheFlush_7eedd5() { ::nfs::file::DiskFileCache::Flush(); }
}
NFS_BIND_CODE(0x007ef205, nfs::file::CacheCopy_7ef205);
NFS_DIAGNOSTIC_CODE(0x007ef205, nfs::file::CacheCopy_7ef205);
NFS_BIND_CODE(0x007eef91, nfs::sweep53::CacheInsert_7eef91);
NFS_DIAGNOSTIC_CODE(0x007eef91, nfs::sweep53::CacheInsert_7eef91);
NFS_BIND_CODE(0x007ef0f8, nfs::file::Cached_7ef0f8);
NFS_DIAGNOSTIC_CODE(0x007ef0f8, nfs::file::Cached_7ef0f8);
NFS_BIND_CODE(0x007ef647, nfs::file::CacheStore_7ef647);
NFS_DIAGNOSTIC_CODE(0x007ef647, nfs::file::CacheStore_7ef647);
NFS_BIND_CODE(0x007ef0ef, nfs::file::CompareNames_7ef0ef);
NFS_DIAGNOSTIC_CODE(0x007ef0ef, nfs::file::CompareNames_7ef0ef);
NFS_BIND_CODE(0x007eedd5, nfs::sweep53::CacheFlush_7eedd5);
NFS_DIAGNOSTIC_CODE(0x007eedd5, nfs::sweep53::CacheFlush_7eedd5);
