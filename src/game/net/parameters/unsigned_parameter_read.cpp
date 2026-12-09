#include "game/net/parameters/parameter_value_reader.h"
#include "game/string/numbers/integer_parser.h"
#include "core/hook.h"

namespace nfs::net {

unsigned ParameterValueReader::ParseUnsigned32(const char* text, const char** stop, int radix) {
    return str::numbers::IntegerParser::Parse(text, stop, radix, 1u);
}

} // namespace nfs::net

NFS_BIND_CODE(0x0085ea90, nfs::net::ParameterValueReader::ParseUnsigned32);
NFS_DIAGNOSTIC_CODE(0x0085ea90, nfs::net::ParameterValueReader::ParseUnsigned32);
