#pragma once

namespace nfs::net {

// The historical HTTP-date grammar, including its permissive partial fields.
class HttpDate {
public:
    static unsigned Parse(const char* text);
};

}  // namespace nfs::net
