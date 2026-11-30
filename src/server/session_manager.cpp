<<<<<<< HEAD
#include "session_manager.h"

namespace chat {

bool SessionManager::add_session(const std::string &username, int client_fd) {
    if (username.empty() || client_fd < 0) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mtx_);

    // Prevent duplicate logins for already-active users
    if (user_to_fd_.find(username) != user_to_fd_.end()) {
        return false;
    }

    // Clean up any stale mapping associated with this fd
    auto stale_it = fd_to_user_.find(client_fd);
    if (stale_it != fd_to_user_.end()) {
        user_to_fd_.erase(stale_it->second);
        fd_to_user_.erase(stale_it);
    }

    user_to_fd_[username] = client_fd;
    fd_to_user_[client_fd] = username;
    return true;
}

void SessionManager::remove_by_username(const std::string &username) {
    std::lock_guard<std::mutex> lock(mtx_);

    auto it = user_to_fd_.find(username);
    if (it != user_to_fd_.end()) {
        fd_to_user_.erase(it->second);
        user_to_fd_.erase(it);
    }
}

std::string SessionManager::remove_by_fd(int client_fd) {
    std::lock_guard<std::mutex> lock(mtx_);

    auto it = fd_to_user_.find(client_fd);
    if (it == fd_to_user_.end()) {
        return "";
    }

    std::string username = it->second;
    user_to_fd_.erase(username);
    fd_to_user_.erase(it);
    return username;
}

int SessionManager::get_socket(const std::string &username) const {
    std::lock_guard<std::mutex> lock(mtx_);

    auto it = user_to_fd_.find(username);
    return (it != user_to_fd_.end()) ? it->second : -1;
}

bool SessionManager::is_online(const std::string &username) const {
    std::lock_guard<std::mutex> lock(mtx_);
    return user_to_fd_.find(username) != user_to_fd_.end();
}

std::vector<std::string> SessionManager::get_online_users() const {
    std::lock_guard<std::mutex> lock(mtx_);

    std::vector<std::string> users;
    users.reserve(user_to_fd_.size());
    for (const auto &pair : user_to_fd_) {
        users.push_back(pair.first);
    }
    return users;
}

std::vector<std::pair<std::string, int>> SessionManager::get_all_sessions() const {
    std::lock_guard<std::mutex> lock(mtx_);

    std::vector<std::pair<std::string, int>> sessions;
    sessions.reserve(user_to_fd_.size());
    for (const auto &pair : user_to_fd_) {
        sessions.emplace_back(pair.first, pair.second);
    }
    return sessions;
}

size_t SessionManager::active_count() const {
    std::lock_guard<std::mutex> lock(mtx_);
    return user_to_fd_.size();
=======
/**
 * @file session_manager.cpp
 * @brief Online-user table and per-socket send serialization.
 */
#include "session_manager.h"

#include <algorithm>

#include "network.h"

namespace chat {

bool Session::send(const Packet &pkt) {
    std::lock_guard<std::mutex> lock(send_mtx_);
    if (closed_) return false;
    return send_packet(fd_, pkt);
}

void Session::mark_closed() {
    std::lock_guard<std::mutex> lock(send_mtx_);
    closed_ = true;
}

SessionManager::AddResult SessionManager::add(const SessionPtr &session, size_t max_sessions) {
    std::lock_guard<std::mutex> lock(mtx_);
    // Check-and-insert happen under the same lock: two simultaneous logins with
    // the same name cannot both succeed.
    if (sessions_.count(session->username())) return AddResult::AlreadyConnected;
    if (max_sessions > 0 && sessions_.size() >= max_sessions) return AddResult::ServerFull;
    sessions_.emplace(session->username(), session);
    return AddResult::Added;
}

void SessionManager::remove(const SessionPtr &session) {
    std::lock_guard<std::mutex> lock(mtx_);
    auto it = sessions_.find(session->username());
    if (it != sessions_.end() && it->second == session) sessions_.erase(it);
}

SessionPtr SessionManager::find(const std::string &username) const {
    std::lock_guard<std::mutex> lock(mtx_);
    auto it = sessions_.find(username);
    return it == sessions_.end() ? nullptr : it->second;
}

std::vector<std::string> SessionManager::online_users() const {
    std::vector<std::string> names;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        names.reserve(sessions_.size());
        for (const auto &kv : sessions_) names.push_back(kv.first);
    }
    std::sort(names.begin(), names.end());
    return names;
}

std::vector<SessionPtr> SessionManager::all() const {
    std::lock_guard<std::mutex> lock(mtx_);
    std::vector<SessionPtr> out;
    out.reserve(sessions_.size());
    for (const auto &kv : sessions_) out.push_back(kv.second);
    return out;
}

size_t SessionManager::count() const {
    std::lock_guard<std::mutex> lock(mtx_);
    return sessions_.size();
}

std::mutex &SessionManager::delivery_lock(const std::string &username) {
    std::lock_guard<std::mutex> lock(locks_mtx_);
    auto &slot = delivery_locks_[username];
    if (!slot) slot = std::make_unique<std::mutex>();
    return *slot;  // stable address: entries are never erased
>>>>>>> origin/master
}

}  // namespace chat
