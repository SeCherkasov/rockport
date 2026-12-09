#pragma once

namespace nfs::net {

// Borrowed connection used by the framed outgoing stream. The connection's
// other fields and its allocation are owned by the transport.
struct OutgoingMessageStream {
    static OutgoingMessageStream* Borrow(void* connection) {
        return static_cast<OutgoingMessageStream*>(connection);
    }

    // Negative length measures a NUL-terminated payload, including its NUL.
    // The cdecl entry keeps the five original words live across callbacks.
    __attribute__((naked, noipa))
    static int Append(OutgoingMessageStream* connection, unsigned firstTag,
                      unsigned secondTag, const void* payload, int length);

private:
    struct Arguments;
    static void StoreHeader(volatile unsigned char* block, unsigned size,
                            const Arguments* arguments);
    __attribute__((noipa, force_align_arg_pointer))
    static int AppendBorrowed(const Arguments* arguments);
};

}  // namespace nfs::net
