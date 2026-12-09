#pragma once

// A crash reporter for the log.
//
// When a replacement is wrong the game usually dies at once, and the log up to
// that point says only which functions were installed — not which one lied.
// This turns the death itself into a line in the log: what the fault was, at
// what address, and in whose code.
//
// Addresses inside speed.exe are printed as they are, so they can be looked up
// straight away:  PYTHONPATH=tools python3 -m nfsre func 0x00454760 --asm

// The same handler carries the write watch of `watch` in nfsmw_decomp.cfg: the
// pages holding a watched range are made read-only, and every write that lands
// inside the range becomes a line in the log naming the instruction that did
// it. See core/config.h for why.

namespace nfs {

void InstallCrashHandler();

// Where an address lives: ours, the game's, or a system module. That alone
// usually says whether a replacement is at fault. Written to the log as a line
// of its own, under the given label.
void DescribeAddress(const char* label, const void* address);

// Slots on the stack that point into executable memory, top down. There is no
// debug information anywhere, so these are candidates for return addresses and
// not a call chain: stale slots look exactly like live ones.
void ScanStack(const void* stack_pointer);

// The real call chain, as far as the frame pointers go: [ebp] is the next
// frame and [ebp+4] the address it returns to. Unlike ScanStack this prints
// no stale slots at all, and unlike ScanStack it stops early wherever a body
// was built without a frame pointer -- the two answer different questions and
// the report wants both. MSVC 7.1 kept ebp in most of the game, so the chain
// usually reaches out of our code and names the game's caller.
void WalkFrames(const void* frame_pointer, const void* instruction);

// Arms whatever `watch` ranges the config named. Called after the replacements
// are in, so that installing them is not what the log fills up with.
void ArmWatches();

}  // namespace nfs
