#pragma once

namespace nfs::net {

// Classifies the encoded DER identifier used by certificate names and algorithms.
class CertificateObjectIdentifiers {
public:
    // Signed length is compared against each encoded prefix; unknown returns zero.
    static unsigned Find(const unsigned char* encoded, int length);
};

}  // namespace nfs::net
