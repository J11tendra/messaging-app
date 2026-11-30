<<<<<<< HEAD
#include "receiver_thread.h"

#include <iostream>
#include <string>
#include <cstdlib>

=======
/**
 * @file receiver_thread.cpp
 * @brief Displays server packets as they arrive.
 */
#include "receiver_thread.h"

#include <unistd.h>

#include "console.h"
#include "network.h"
>>>>>>> origin/master
#include "protocol.h"

namespace chat {

<<<<<<< HEAD
void run_receiver_thread(ReceiverContext ctx) {
    const int sock_fd = ctx.sock_fd;
    std::atomic<bool> *running = ctx.running;
    std::atomic<bool> *connected = ctx.connected;

    Packet pkt;

    while ((!running || running->load()) && (!connected || connected->load())) {
        if (!recv_packet(sock_fd, pkt)) {
            if (connected && connected->load()) {
                std::cout << "\n[info] Server connection closed.\n> " << std::flush;
                connected->store(false);
            }
            break;
        }

        const auto type = static_cast<ResponseType>(pkt.type);

        if (type == ResponseType::SERVER_SHUTDOWN) {
            std::cout << "\nServer shutting down...\n" << std::flush;
            if (connected) connected->store(false);
            if (running) running->store(false);
            std::exit(0);
        }

        switch (type) {
            case ResponseType::MSG_REALTIME: {
                // Real-time message format required by project doc:
                // "Message from <sender>: <message text>"
                std::cout << "\nMessage from " << pkt.get_sender() << ": "
                          << pkt.get_payload() << "\n> " << std::flush;
                break;
            }

            case ResponseType::RESP_UNREAD: {
                // Offline unread message delivered at login
                std::cout << "\n[Unread] Message from " << pkt.get_sender() << ": "
                          << pkt.get_payload() << "\n> " << std::flush;
                break;
            }

            case ResponseType::RESP_HISTORY: {
                std::cout << "\n" << pkt.get_payload() << "> " << std::flush;
                break;
            }

            case ResponseType::RESP_USERLIST: {
                std::cout << "\n" << pkt.get_payload() << "\n> " << std::flush;
                break;
            }

            case ResponseType::RESP_ERROR: {
                std::cout << "\n[Error] " << pkt.get_payload() << "\n> " << std::flush;
                break;
            }

            case ResponseType::RESP_SUCCESS: {
                std::cout << "\n" << pkt.get_payload() << "\n> " << std::flush;
                break;
            }

=======
namespace {
void wake_main(int fd) {
    const char c = 'R';
    ssize_t ignored = ::write(fd, &c, 1);
    (void)ignored;
}
}  // namespace

void run_receiver_thread(ReceiverContext ctx) {
    Packet pkt;
    while (recv_packet(ctx.sock_fd, pkt)) {
        switch (static_cast<ResponseType>(pkt.type)) {
            case ResponseType::MSG_REALTIME:
                // Format required by the brief.
                console_print("Message from " + pkt.get_sender() + ": " + pkt.get_payload());
                break;
            case ResponseType::RESP_UNREAD:
                console_print("[unread] Message from " + pkt.get_sender() + ": " + pkt.get_payload());
                break;
            case ResponseType::RESP_ERROR:
                console_print("[error] " + pkt.get_payload());
                break;
            case ResponseType::SERVER_SHUTDOWN:
                console_print(pkt.get_payload(), false);  // "Server shutting down..."
                ctx.server_gone->store(true);
                wake_main(ctx.wake_fd);
                return;
            case ResponseType::RESP_HISTORY:
            case ResponseType::RESP_USERLIST:
            case ResponseType::RESP_SUCCESS:
            case ResponseType::RESP_INFO:
                console_print(pkt.get_payload());
                break;
>>>>>>> origin/master
            default:
                break;
        }
    }
<<<<<<< HEAD

    if (connected) {
        connected->store(false);
    }
=======
    // Socket closed without a shutdown broadcast.
    if (!ctx.quitting->load()) {
        console_print("[info] Connection to server lost.", false);
        ctx.server_gone->store(true);
    }
    wake_main(ctx.wake_fd);
>>>>>>> origin/master
}

}  // namespace chat
