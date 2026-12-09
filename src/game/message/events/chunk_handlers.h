#pragma once

namespace nfs::message::chunk_handlers {

// The archive loader relays the last handler's full return word.
using LoadHandler = unsigned(void* data, void* context);
// The recorder's reply is discarded by the list dispatchers.
using ItemHandler = void(void* item);
// This view is the existing GameplayHandler consumer packet; its reply is ignored.
using FilterHandler = void(void* target, unsigned zero, void* idAndPayload,
                           unsigned one, unsigned char* keep);
// DispatchFive transports five uninterpreted DWORDs and exposes only AL.
using FiveWordHandler = unsigned char(unsigned, unsigned, unsigned, unsigned, unsigned);

ItemHandler* FindRecorder(unsigned id);
// The closure API stores this pointer opaquely; invocation belongs to Lua.
void* FindScriptProcedure(unsigned id);
FilterHandler* FindFilter(unsigned id);
LoadHandler* FindLoader(unsigned id);
unsigned char DispatchFive(unsigned id, unsigned a1, unsigned a2,
                           unsigned a3, unsigned a4, unsigned a5);
void DispatchRecord(void* item, unsigned argument);
void DispatchItem(void* item);
void DispatchListEntry(void* list, unsigned index);

}  // namespace nfs::message::chunk_handlers
