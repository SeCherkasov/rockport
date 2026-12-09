#include "game/net/transport/certificate_object_identifiers.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include <cstddef>

namespace nfs::net {
namespace {

struct __attribute__((packed, may_alias)) CertificateIdentifierRecord {
    unsigned value;
    unsigned length;
    unsigned char encoded[16];
};
static_assert(sizeof(CertificateIdentifierRecord) == 0x18);
static_assert(offsetof(CertificateIdentifierRecord, encoded) == 8);

// Keep the original left-to-right byte comparison and stop at its first mismatch.
bool SameIdentifier(const void* left, const void* right, unsigned count) {
    const void* first = left;
    const void* second = right;
    unsigned char equal;
    __asm__ volatile("repe cmpsb\n\tsete %0"
                     : "=&q"(equal), "+S"(first), "+D"(second), "+c"(count)
                     :
                     : "cc", "memory");
    return equal != 0;
}

}  // namespace

// 0x00858D80, cdecl (encoded bytes, signed length), unsigned EAX, plain ret.
unsigned CertificateObjectIdentifiers::Find(const unsigned char* encoded, int length) {
    const CertificateIdentifierRecord* record =
        ::nfs::OpaqueAt<const CertificateIdentifierRecord>(NFS_AT(rdata_008C76A8));
    for (;;) {
        const unsigned width = record->length;
        if (length >= static_cast<int>(width) &&
            SameIdentifier(encoded, record->encoded, width)) {
            return record->value;
        }
        if (record[1].value == 0u) {
            return 0;
        }
        ++record;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00858d80, nfs::net::CertificateObjectIdentifiers::Find);
NFS_DIAGNOSTIC_CODE(0x00858d80, nfs::net::CertificateObjectIdentifiers::Find);
