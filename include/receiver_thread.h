<<<<<<< HEAD
=======
/**
 * @file receiver_thread.h
 * @brief Client background thread: displays incoming packets in real time
 *        while the main thread keeps reading user commands.
 */
>>>>>>> origin/master
#ifndef RECEIVER_THREAD_H
#define RECEIVER_THREAD_H

#include <atomic>

namespace chat {

struct ReceiverContext {
    int sock_fd{-1};
<<<<<<< HEAD
    std::atomic<bool> *running{nullptr};
    std::atomic<bool> *connected{nullptr};
};

// Dual-thread client receiver loop: continuously receives asynchronous incoming
// messages and server notifications while user interacts with the CLI.
=======
    std::atomic<bool> *server_gone{nullptr};  // set when server shut down / connection lost
    std::atomic<bool> *quitting{nullptr};     // set by main thread during our own shutdown
    int wake_fd{-1};                          // pipe write end: tells main thread we stopped
};

/** Runs until the socket closes or the server broadcasts shutdown. */
>>>>>>> origin/master
void run_receiver_thread(ReceiverContext ctx);

}  // namespace chat

<<<<<<< HEAD
#endif // RECEIVER_THREAD_H
=======
#endif  // RECEIVER_THREAD_H
>>>>>>> origin/master
