#include "core/hook.h"

// One property of a session, asked for by name.
//
// The name is a four-character code passed as a word, and the seven the
// function knows are 'host', 'join', 'hoip', 'hprt', 'peip', 'pprt' and
// 'sock' — spelled here as the integers the original compares against, because
// that is what they are: the bytes read back in the order they were written,
// which on this machine puts the first letter in the high byte.
//
// Five of the seven hand back a field unchanged. The other two are questions
// about the same field at +0xAC: 'host' is true when it is zero and 'join' is
// true when it is one, so the field is a role and the two are asking which
// side of the session this is. Anything else answers zero, which is
// indistinguishable from a field that happens to be zero — the caller has to
// know which codes exist.

namespace nfs::net {
namespace {

unsigned Field(const void* session, unsigned offset) {
    return *reinterpret_cast<const unsigned*>(
        static_cast<const unsigned char*>(session) + offset);
}

}  // namespace

unsigned QueryProperty(const void* session, unsigned code) {
    switch (code) {
        case 0x686f7374u:  // 'host'
            return Field(session, 0xac) == 0;
        case 0x6a6f696eu:  // 'join'
            return Field(session, 0xac) == 1;
        case 0x686f6970u:  // 'hoip'
            return Field(session, 0xb0);
        case 0x68707274u:  // 'hprt'
            return Field(session, 0xb4);
        case 0x70656970u:  // 'peip'
            return Field(session, 0xb8);
        case 0x70707274u:  // 'pprt'
            return Field(session, 0xbc);
        case 0x736f636bu:  // 'sock'
            return Field(session, 0xc0);
        default:
            return 0;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083ea90, nfs::net::QueryProperty);
NFS_DIAGNOSTIC_CODE(0x0083ea90, nfs::net::QueryProperty);
