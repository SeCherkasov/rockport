#pragma once

// A watchdog for the log.
//
// The crash reporter answers the fault the processor raises. A hang raises
// nothing: a loop that never ends, a wait that never returns and a deadlock
// between two threads all look, from the outside, like a process that is
// simply busy. Neither the reporter nor any of the twenty-six mechanical
// checks has anything to say about them.
//
// Two questions are asked here, and they are independent on purpose, because
// each is blind exactly where the other sees:
//
//   * does the main thread move at all -- its eip and esp are sampled once a
//     second, and a thread standing on the same instruction with an unmoved
//     stack is not working, whatever it looks like;
//   * does the window still pump its queue -- a thread can spin round a loop
//     for ever, moving eip and esp all the while, and the only thing that
//     notices is that messages stop being answered.
//
// Third, and the cheapest of the three: the log gets a line every half minute
// whether anything is wrong or not. Until now it went quiet ninety seconds
// after startup, so a game that died twenty minutes in left nothing behind
// saying which minute it reached.

namespace nfs {

void StartWatchdog();

// Start sampling where the main thread is, if nfsmw_decomp.cfg asked for
// it with a `profile` line. Called after StartWatchdog, which is what
// finds the thread to sample.
void StartProfiler();

// Written from DllMain when the process is going down of its own accord. A log
// that ends without this line ended for some other reason -- which is the
// point of writing it.
void LogProcessExit();

}  // namespace nfs
