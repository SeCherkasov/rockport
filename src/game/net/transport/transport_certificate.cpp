#include "game/net/transport/transport_certificate.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/network_public_key_state.h"
#include "game/net/transport/network_md5_state.h"
#include "game/net/transport/network_sha1_state.h"
#include "game/net/transport/certificate_object_identifiers.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"





// The server certificate of a secure session: an X.509 record in DER read
// field by field into a block of 0x4C8 bytes, then checked against the
// session's host name and the built-in authorities.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00858D10, the DER header reader: the cursor in eax, the word for the tag
// in ecx, the word for the length in esi, the end in edi, nothing on the
// stack, bare `ret`; the answer in eax is the cursor past the header, or
// null. Each of the twenty-two calls from 0x00858E00 loads all four.


namespace {

// 0x00858BE0 / 0x00858C30 -- cdecl (data, length, out): the MD5 and the SHA-1
// digest of a block; nothing is answered.
// 0x00858C80 -- the signature opened with an authority's key: the digest
// size in ecx, the signature length in edx (`mov edi,ecx`, `mov esi,edx` at
// 0x00858C9B/0x00858CA3, eax written first), then (authority, signature,
// out) on the stack, bare `ret`, the caller clears three words.
// 0x007D6CB0: the /GS cookie check, the saved word in ecx.

// The bounded name copy the original expands at each of its fourteen sites
// (0x00859038..0x0085916A and the like): at most 0x1F bytes of `length`, a
// terminator after them; a length of zero or less writes the terminator
// alone. The cursor goes through Opaque so the walk stays a walk.
inline void CopyName_858e00(unsigned char* to, const unsigned char* from,
                            int length) {
    unsigned char* out = to;
    int room = 0x20;
    if (length > 0) {
        for (;;) {
            if (room <= 1) {
                break;
            }
            out = ::nfs::Opaque(out);
            *out = from[out - to];
            ++out;
            --room;
            if (length + room - 0x20 <= 0) {
                break;
            }
        }
        if (room <= 0) {
            return;
        }
    }
    *out = 0;
}

// The inline string compare (0x00859735 and the five at 0x008597E8..): only
// whether the two differ is ever asked.
inline bool TextDiffers_858e00(const unsigned char* left,
                               const unsigned char* right) {
    for (;;) {
        left = ::nfs::Opaque(left);
        const unsigned char byte = *left;
        if (byte != *right) {
            return true;
        }
        if (byte == 0) {
            return false;
        }
        ++left;
        ++right;
    }
}

// One distinguished name (0x00858FE0..0x0085918E for the issuer,
// 0x008592A6..0x00859479 for the subject): walk the headers up to `end`,
// stepping into every SEQUENCE and SET; an object identifier chooses the
// field, a PrintableString or T61String (0x13/0x14) of fields 1..6 lands in
// the matching 0x20-byte slot of `names`, and every string clears the
// choice. Other tags are stepped over and keep it.
inline void ReadNames_858e00(const unsigned char* at, const unsigned char* end,
                             unsigned char* names, unsigned* tag,
                             unsigned* length) {
    int field = 0;
    at = TransportCertificate::ReadDerHeader(at, end, tag, length);
    while (at != nullptr) {
        const unsigned kind = *tag;
        if (kind != 0x30u && kind != 0x31u) {
            const unsigned size = *length;
            if (kind == 6u) {
                field = static_cast<int>(CertificateObjectIdentifiers::Find(at, static_cast<int>(size)));
            } else if (kind == 0x13u || kind == 0x14u) {
                if (field >= 1 && field <= 6) {
                    CopyName_858e00(names + (field - 1) * 0x20, at,
                                    static_cast<int>(size));
                }
                field = 0;
            }
            at += size;
        }
        at = TransportCertificate::ReadDerHeader(at, end, tag, length);
    }
}

// The INTEGER of the RSA key (0x00859692..0x00859726): a leading zero byte
// is dropped, the count goes to `count` and the bytes after it.
inline void CopyInteger_858e00(unsigned char* count,
                               const unsigned char* from, unsigned length) {
    if (*from == 0) {
        At<unsigned>(count, 0) = length - 1;
        ::nfs::CopyBlock(count + 4, from + 1, length - 1);
    } else {
        At<unsigned>(count, 0) = length;
        ::nfs::CopyBlock(count + 4, from, length);
    }
}

// The body of 0x00858E00 without the cookie. Block layout, as the original
// fills it: +0x004 six issuer names, +0x0C4 six subject names (0x20 each),
// +0x184/+0x1A4 the two UTCTimes, +0x1C4 serial length and +0x1C8 its bytes
// (0x20), +0x1E8 the signature method, +0x1EC/+0x1F0 the signature (0x80),
// +0x270 the key method, +0x2B4/+0x2B8 the key bits (0x100), +0x3B8/+0x3BC
// the modulus and +0x440/+0x444 the exponent (0x81 each).
inline int ParseBody_858e00(unsigned char* session, unsigned char* cert,
                            const unsigned char* data, int size) {
    const unsigned char* const end = data + size;
    unsigned tag;
    unsigned length;
    ::nfs::ZeroWordsBlock(cert, 0x132);

    // 0x00858E28..0x00858E6F: the outer SEQUENCE, then the TBS SEQUENCE,
    // whose header start and length (plus its four header bytes) are hashed.
    const unsigned char* at = TransportCertificate::ReadDerHeader(data, end, &tag, &length);
    if (at == nullptr || tag != 0x30u) {
        return -1;
    }
    const unsigned char* const signedStart = at;
    at = TransportCertificate::ReadDerHeader(at, end, &tag, &length);
    if (at == nullptr || tag != 0x30u) {
        return -2;
    }
    const unsigned signedLength = length + 4;
    const unsigned char* const signedEnd = at + length;

    // 0x00858E7F..0x00858EE0: anything but an INTEGER first is the [0]
    // version, stepped over with a header walk of its own that never looks
    // at the tag and bounds itself by the whole record.
    if (*at != 2) {
        if (at == end) {
            return -3;
        }
        ++at;
        if (at == end) {
            return -3;
        }
        unsigned skip = *at;
        ++at;
        if (skip > 0x7fu) {
            int count = static_cast<int>(skip & 0x7fu);
            skip = 0;
            while (count > 0) {
                if (at == end) {
                    return -3;
                }
                skip = (skip << 8) | *at;
                ++at;
                --count;
            }
        }
        length = skip;
        if (at == nullptr) {
            return -3;
        }
        at += skip;
    }

    // 0x00858EE2..0x00858F30: the serial number, at most 0x20 bytes.
    at = TransportCertificate::ReadDerHeader(at, signedEnd, &tag, &length);
    if (at == nullptr) {
        return -4;
    }
    if (static_cast<int>(length) < 0 || length > 0x20u) {
        return -4;
    }
    At<unsigned>(cert, 0x1c4) = length;
    ::nfs::CopyBlock(cert + 0x1c8, at, length);
    at += length;

    // 0x00858F32..0x00858FAC: the signature method of the signed part.
    at = TransportCertificate::ReadDerHeader(at, signedEnd, &tag, &length);
    if (at == nullptr || tag != 0x30u) {
        return -5;
    }
    const unsigned char* const methodEnd = at + length;
    at = TransportCertificate::ReadDerHeader(at, signedEnd, &tag, &length);
    if (at == nullptr || tag != 6u) {
        return -6;
    }
    const int method =
        static_cast<int>(CertificateObjectIdentifiers::Find(at, static_cast<int>(length)));
    At<int>(cert, 0x1e8) = method;
    if (method == 0) {
        return -7;
    }

    // 0x00858FAD..0x0085918E: the issuer.
    at = TransportCertificate::ReadDerHeader(methodEnd, signedEnd, &tag, &length);
    if (at == nullptr || tag != 0x30u) {
        return -8;
    }
    const unsigned char* const issuerEnd = at + length;
    ReadNames_858e00(at, issuerEnd, cert + 0x4, &tag, &length);

    // 0x0085918E..0x0085926F: the validity, two UTCTimes.
    at = TransportCertificate::ReadDerHeader(issuerEnd, end, &tag, &length);
    if (at == nullptr || tag != 0x30u) {
        return -9;
    }
    at = TransportCertificate::ReadDerHeader(at, end, &tag, &length);
    if (at == nullptr || tag != 0x17u) {
        return -10;
    }
    CopyName_858e00(cert + 0x184, at, static_cast<int>(length));
    at = TransportCertificate::ReadDerHeader(at + length, end, &tag, &length);
    if (at == nullptr || tag != 0x17u) {
        return -11;
    }
    CopyName_858e00(cert + 0x1a4, at, static_cast<int>(length));

    // 0x0085926F..0x00859479: the subject.
    at = TransportCertificate::ReadDerHeader(at + length, end, &tag, &length);
    if (at == nullptr || tag != 0x30u) {
        return -12;
    }
    const unsigned char* const subjectEnd = at + length;
    ReadNames_858e00(at, subjectEnd, cert + 0xc4, &tag, &length);

    // 0x00859479..0x00859561: the key: its method and its bit string.
    at = TransportCertificate::ReadDerHeader(subjectEnd, end, &tag, &length);
    if (at == nullptr || tag != 0x30u) {
        return -13;
    }
    at = TransportCertificate::ReadDerHeader(at, end, &tag, &length);
    if (at == nullptr || tag != 0x30u) {
        return -14;
    }
    const unsigned char* const keyMethodEnd = at + length;
    at = TransportCertificate::ReadDerHeader(at, keyMethodEnd, &tag, &length);
    if (at == nullptr || tag != 6u) {
        return -15;
    }
    At<int>(cert, 0x270) =
        static_cast<int>(CertificateObjectIdentifiers::Find(at, static_cast<int>(length)));
    at = TransportCertificate::ReadDerHeader(keyMethodEnd, end, &tag, &length);
    if (at == nullptr || tag != 3u) {
        return -16;
    }
    if (static_cast<int>(length) < 1 || length > 0x100u) {
        return -16;
    }
    At<unsigned>(cert, 0x2b4) = length - 1;
    unsigned char* const keyBits = cert + 0x2b8;
    ::nfs::CopyBlock(keyBits, at + 1, length - 1);

    // 0x00859558..0x00859621: the outer signature method and the signature.
    // The method's header is read from the end of the signed part with the
    // end of the inner method as the bound, as the original passes them.
    at = TransportCertificate::ReadDerHeader(signedEnd, methodEnd, &tag, &length);
    if (at == nullptr || tag != 0x30u) {
        return -18;
    }
    const unsigned char* const outerMethodEnd = at + length;
    at = TransportCertificate::ReadDerHeader(at, outerMethodEnd, &tag, &length);
    if (at == nullptr || tag != 6u) {
        return -19;
    }
    At<int>(cert, 0x1e8) =
        static_cast<int>(CertificateObjectIdentifiers::Find(at, static_cast<int>(length)));
    at = TransportCertificate::ReadDerHeader(outerMethodEnd, end, &tag, &length);
    if (at == nullptr || tag != 3u) {
        return -20;
    }
    const unsigned signatureLength = length - 1;
    if (static_cast<int>(signatureLength) < 0 || signatureLength > 0x80u) {
        return -20;
    }
    At<unsigned>(cert, 0x1ec) = signatureLength;
    ::nfs::CopyBlock(cert + 0x1f0, at + 1, signatureLength);

    // 0x00859621..0x00859726: an RSA key (method 7) is opened into modulus
    // and exponent.
    if (At<int>(cert, 0x270) == 7) {
        at = TransportCertificate::ReadDerHeader(keyBits, keyBits + At<unsigned>(cert, 0x2b4), &tag, &length);
        if (at == nullptr || tag != 0x30u) {
            return -21;
        }
        at = TransportCertificate::ReadDerHeader(at, keyBits + At<unsigned>(cert, 0x2b4), &tag, &length);
        if (at == nullptr || tag != 2u) {
            return -22;
        }
        if (static_cast<int>(length) < 4 || length > 0x81u) {
            return -22;
        }
        CopyInteger_858e00(cert + 0x3b8, at, length);
        at += length;
        at = TransportCertificate::ReadDerHeader(at, keyBits + At<unsigned>(cert, 0x2b4), &tag, &length);
        if (at == nullptr || tag != 2u) {
            return -23;
        }
        if (static_cast<int>(length) < 1 || length > 0x81u) {
            return -23;
        }
        CopyInteger_858e00(cert + 0x440, at, length);
    }

    // 0x00859728..0x008597D0: the last subject name must be the host name
    // the session was opened for.
    if (TextDiffers_858e00(session + 0x8, cert + 0x164)) {
        return -24;
    }

    // 0x008597D1..0x00859952: the authority whose five names match the
    // issuer's (0x24-byte records at 0x008C7920, a null first name ends
    // them), and whose key is as long as the signature.
    unsigned char* authority = ::nfs::OpaqueAt<unsigned char>(NFS_AT(rdata_008C7920));
    if (At<unsigned char*>(authority, 0x0) == nullptr) {
        return -25;
    }
    for (;;) {
        if (!TextDiffers_858e00(At<unsigned char*>(authority, 0x0),
                                cert + 0x4) &&
            !TextDiffers_858e00(At<unsigned char*>(authority, 0x4),
                                cert + 0x24) &&
            !TextDiffers_858e00(At<unsigned char*>(authority, 0x8),
                                cert + 0x44) &&
            !TextDiffers_858e00(At<unsigned char*>(authority, 0xc),
                                cert + 0x64) &&
            !TextDiffers_858e00(At<unsigned char*>(authority, 0x14),
                                cert + 0xa4)) {
            break;
        }
        authority += 0x24;
        if (At<unsigned char*>(authority, 0x0) == nullptr) {
            return -25;
        }
    }
    if (At<unsigned char*>(authority, 0x0) == nullptr) {
        return -25;
    }
    if (At<unsigned>(authority, 0x1c) != At<unsigned>(cert, 0x1ec)) {
        return -26;
    }

    // 0x00859953..0x008599D1: digest the signed part (method 8 MD5, 9
    // SHA-1, anything else nothing), open the signature with the
    // authority's key and compare the two over the digest's size.
    unsigned char digest[0x14];
    unsigned char opened[0x14];
    unsigned digestSize;
    const int signedWith = At<int>(cert, 0x1e8);
    if (signedWith == 8) {
        NetworkMd5State::Digest(
            signedStart, static_cast<int>(signedLength), digest);
        digestSize = 0x10;
    } else if (signedWith == 9) {
        NetworkSha1State::Digest(
            signedStart, static_cast<int>(signedLength), digest);
        digestSize = 0x14;
    } else {
        digestSize = 0;
    }
    NetworkPublicKeyState::OpenSignature(
        0, At<unsigned>(cert, 0x1ec), digestSize, authority, cert + 0x1f0,
        opened);
    for (unsigned index = 0; index < digestSize; ++index) {
        if (::nfs::Opaque(digest)[index] != opened[index]) {
            return -27;
        }
    }
    return 0;
}

}  // namespace

// 0x00858E00, 3413 bytes. Read and check the server certificate of a
// secure session: cdecl (session, block, data, length), bare `ret`; zero
// when the record parses, names the session's host (session+0x8) and is
// signed by one of the built-in authorities, and -1..-27 (no -17) naming
// the step that failed. The /GS cookie at 0x00906980 is checked on every
// way out (0x007D6CB0).
int TransportCertificate::Read(void* session, void* block,
                           const unsigned char* data, int length) {
    const unsigned cookie = runtime::StackCookie::Capture();
    const int answer =
        ParseBody_858e00(static_cast<unsigned char*>(session),
                         static_cast<unsigned char*>(block), data, length);
    runtime::StackCookie::Check(cookie);
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00858e00, nfs::net::TransportCertificate::Read);
NFS_DIAGNOSTIC_CODE(0x00858e00, nfs::net::TransportCertificate::Read);
