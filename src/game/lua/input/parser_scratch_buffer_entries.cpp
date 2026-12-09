#include "game/lua/input/parser_scratch_buffer.h"
#include "core/hook.h"

NFS_BIND_CODE(0x006085b0, nfs::lua::ParserScratchBuffer::Reserve);
NFS_DIAGNOSTIC_CODE(0x006085b0, nfs::lua::ParserScratchBuffer::Reserve);
NFS_BIND_CODE(0x00608650, nfs::lua::InlineParserScratchBuffer::Initialize);
NFS_DIAGNOSTIC_CODE(0x00608650, nfs::lua::InlineParserScratchBuffer::Initialize);
