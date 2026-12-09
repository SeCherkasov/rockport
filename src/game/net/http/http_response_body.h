#pragma once

namespace nfs::net {

class HttpResponseBody {
public:
    // Reads or skips a run; preserves the request's signed refusal/EOF replies.
    static int Read(void* request, void* destination, int least, int wanted);
    // Consumes chunk framing and reserves up to room bytes from the current chunk.
    static int TakeChunk(void* request, int room);

private:
    static int ReadIncoming(void* original);
};

}  // namespace nfs::net
