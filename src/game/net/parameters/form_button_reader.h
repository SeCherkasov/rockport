#pragma once

namespace nfs::net {

class FormButtonReader {
public:
    // An absent value leaves the destination unchanged. Nonempty values use
    // one marker byte and up to 0x28 bytes for the terminated label.
    static void Read(const void* document, char* destination, int index);
};

}  // namespace nfs::net
