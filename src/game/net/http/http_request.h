#pragma once

namespace nfs::net {

// Opens HTTP requests, staging optional bodies and managing connection reuse.
class HttpRequest {
public:
    // Advances connection, response head and body states in native order.
    static void Pump(void* request);

    // -1: missing host; -2: request construction failed; 0: started.
    static int Open(void* request, const char* url, int headOnly);

    // POST/PUT: returns the signed count staged, or -1/-2 as above.
    static int Send(void* request, const char* url, const char* body,
        int length, int put);

private:
    static int OpenIncoming(void* original);
    static int SendIncoming(void* original);
};

}  // namespace nfs::net
