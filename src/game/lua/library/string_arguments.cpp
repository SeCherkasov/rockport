#include "game/lua/library/argument_validation.h"
#include "game/lua/state/value_stack.h"
#include "game/lua/values/scalar_text_conversion.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
// 0x00619380, luaL_checklstring: cdecl3/RET0, full borrowed text pointer reply.
const char* LibraryArgumentValidation::CheckString(ValueStack* state, int index,
                                                  unsigned* length) {
    Value* const value = ResolveStringValue(state, index);
    const char* const text = ConvertStringValue(state, value);
    return FinishStringCheck(state, index, length, text);
}

Value* LibraryArgumentValidation::ResolveStringValue(ValueStack* state, int index) {
    if (index > 0) {
        unsigned char* value = reinterpret_cast<unsigned char*>(state->base) +
                               index * 8 - 8;
        if (value >= reinterpret_cast<unsigned char*>(state->top)) {
            value = nullptr;
        }
        return reinterpret_cast<Value*>(value);
    }
    return state->PseudoIndex(index);
}

const char* LibraryArgumentValidation::ConvertStringValue(ValueStack* state,
                                                         Value* value) {
    if (value != nullptr) {
        if (value->kind == 4 || ScalarTextConversion::ConvertNumber(state, value) != 0) {
            // The text-tagged payload is the original full pointer word. Read
            // it after conversion, retaining the selected Value across that call.
            return reinterpret_cast<const char*>(value->payload) + 0x10;
        }
    }
    return nullptr;
}

const char* LibraryArgumentValidation::FinishStringCheck(ValueStack* state, int index,
                                                        unsigned* length,
                                                        const char* text) {
    if (text == nullptr) {
        RejectType(state, index, Value::KindLabel(4u));
    }
    // RejectType may return. Length still comes from the original index lookup,
    // after the held text selection/error callback, before the full text reply.
    if (length != nullptr) {
        *length = ScalarTextConversion::TextLength(state, index);
    }
    return text;
}

// 0x00619410, luaL_optlstring: cdecl4/RET0, full fallback/text pointer reply.
const char* LibraryArgumentValidation::StringOrDefault(ValueStack* state, int index,
                                                      const char* fallback,
                                                      unsigned* length) {
    Value* const value = ResolveStringValue(state, index);
    // The original presence test is signed: tags at or below nil use fallback.
    if (value != nullptr && static_cast<int>(value->kind) > 0) {
        // CheckString deliberately resolves the index again after this precheck.
        return CheckString(state, index, length);
    }
    return PublishDefaultString(fallback, length);
}

const char* LibraryArgumentValidation::PublishDefaultString(const char* fallback,
                                                           unsigned* length) {
    if (length != nullptr) {
        // Complete the borrowed fallback scan before publishing into length;
        // the output may overlap the caller's text storage.
        *length = fallback != nullptr ? ::nfs::TextLength(fallback) : 0;
    }
    return fallback;
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00619380, nfs::lua::LibraryArgumentValidation::CheckString);
NFS_DIAGNOSTIC_CODE(0x00619380, nfs::lua::LibraryArgumentValidation::CheckString);

NFS_BIND_CODE(0x00619410, nfs::lua::LibraryArgumentValidation::StringOrDefault);
NFS_DIAGNOSTIC_CODE(0x00619410, nfs::lua::LibraryArgumentValidation::StringOrDefault);
