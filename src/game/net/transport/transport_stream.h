#pragma once

namespace nfs::net {

struct TransportResetArguments;
struct TransportOpenArguments;

// Connection allocation, protocol lifetime and synchronous I/O. Payload buffers
// passed to Write/Read/Query remain borrowed by the transport.
class TransportStream final {
public:
    // Allocate a cleared connection prefix (cdecl0/full pointer).
    static void* Create() __attribute__((noipa, force_align_arg_pointer));
    // Release socket/resolver, then read the caller's original wanted-store word.
    __attribute__((naked)) static int ResetStore(void* connection, int wantedStore);
    static int Clear(void* connection) __attribute__((noipa, force_align_arg_pointer));
    // Destroy returns no semantic value. Reset keeps the existing store policy.
    static void Destroy(void* connection) __attribute__((noipa, force_align_arg_pointer));
    static int Reset(void* connection) __attribute__((noipa, force_align_arg_pointer));
    // S20 is mutable: a nonpositive port is replaced with the native default.
    __attribute__((naked)) static int Open(void* connection, int wantedStore,
        const char* target, unsigned address, int port);
    static void Service(void* connection) __attribute__((noipa, force_align_arg_pointer));
    // Three cdecl words; negative length selects a NUL-terminated body.
    // The buffered writer copies during the call. Returns a signed byte count.
    static int Write(void* connection, const char* body, int length)
        __attribute__((noipa, force_align_arg_pointer));

    // Three cdecl words. A positive short read adds a NUL inside the capacity;
    // a full-capacity read does not. Returns the signed underlying result.
    static int Read(void* connection, char* destination, int capacity)
        __attribute__((noipa, force_align_arg_pointer));

    // Four cdecl words; the fourth is an answer capacity, not an owned pointer.
    // Non-status queries forward the full socket reply unchanged.
    static int Query(void* connection, unsigned key, void* answer, int room)
        __attribute__((noipa, force_align_arg_pointer));
private:
    static int ResetStoreIncoming(TransportResetArguments*)
        __attribute__((noipa, force_align_arg_pointer));
    static int OpenIncoming(TransportOpenArguments*)
        __attribute__((noipa, force_align_arg_pointer));
};

}  // namespace nfs::net
