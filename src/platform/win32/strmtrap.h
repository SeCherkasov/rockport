#pragma once

// A trap for the rare crash in Advance_4b3030 (0x004B3030).
//
// The crash reads through the cursor at +0x0C of a stream channel handle, and
// on 25 сентября 2026 that cursor held 0x100 while the stream header it
// belongs to still carried its 'STRM' tag. Only two bodies in the image write
// that cursor -- parsechunks (0x004B27D0) and Advance itself -- and both were
// checked against the original instruction by instruction. So either somebody
// else writes into a live handle, or the handle is read after its buffer went
// back to the heap (3 сентября the same body died writing 0xEEEEEEF2, the
// heap's fill for a freed block). The heap address differs from run to run,
// so a `watch` range cannot be named in advance, and a page watch over the
// buffer would break the stream: the ring on the same page is filled by the
// kernel, and a kernel write into a read-only page fails instead of trapping.
//
// What this does instead, only when nfsmw_decomp.cfg says `strmtrap`:
//
//   * every stream buffer laid out by 0x004B2BA0 is remembered: where, how
//     big, which thread, which caller;
//   * every video/audio buffer freed by 0x007F7F1E is marked as freed;
//   * every cursor the two legitimate writers store is copied aside;
//   * Advance, on entry, checks its handle against all three -- a handle of a
//     freed buffer, a cursor outside its buffer, or a cursor that differs from
//     the last one a legitimate writer stored -- and writes the whole picture
//     to the log before it goes on exactly as it would have.
//
// None of it changes what the bodies do: the checks read and log, and the
// body carries on afterwards, crash included.

namespace nfs {

// Reads the config and says in the log whether the trap is armed.
void StartStreamTrap();

// One load of a bool, cheap enough for Advance's entry.
bool StreamTrapOn();

// 0x004B2BA0 laid a stream out in `block`; `table` is the channel table it
// answers.
void NoteStreamMade(void* block, int size, int channels, void* table,
                    const void* caller);

// 0x007F7F1E is about to give `block` back to the heap.
void NoteStreamFreed(void* block, const void* caller);

// A legitimate writer is about to store `cursor` into +0x0C of `handle`.
void NoteCursorStored(void* handle, const void* cursor);

// Advance's entry, before it reads anything through the handle.
void CheckAdvanceEntry(void* handle, const void* caller);

// Advance's walk stepped onto `cursor`, which lies outside the buffer.
void ReportWalkOutside(void* handle, const void* cursor, const void* caller);

}  // namespace nfs
