<<<<<<< HEAD
#include "db.h"

#include <sqlite3.h>
#include <mutex>
#include <iostream>
#include <sstream>
#include <sys/stat.h>
#include <sys/types.h>

#ifdef _WIN32
    #include <direct.h>
#endif

namespace chat {

static sqlite3 *g_db = nullptr;
static std::mutex g_db_mtx;

static void ensure_parent_dir(const std::string &path) {
    size_t last_slash = path.find_last_of("/\\");
    if (last_slash != std::string::npos) {
        std::string dir = path.substr(0, last_slash);
#ifdef _WIN32
        _mkdir(dir.c_str());
#else
        mkdir(dir.c_str(), 0777);
#endif
    }
}

bool db_init(const std::string &db_path) {
    std::lock_guard<std::mutex> lock(g_db_mtx);

    if (g_db) {
        return true; // Already initialized
    }

    ensure_parent_dir(db_path);

    int rc = sqlite3_open(db_path.c_str(), &g_db);
    if (rc != SQLITE_OK) {
        std::cerr << "[Database] Failed to open " << db_path << ": "
                  << (g_db ? sqlite3_errmsg(g_db) : "Unknown error") << "\n";
        if (g_db) {
            sqlite3_close(g_db);
            g_db = nullptr;
        }
        return false;
    }

    sqlite3_busy_timeout(g_db, 5000);

    // Enable foreign keys
    char *err_msg = nullptr;
    sqlite3_exec(g_db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);

    // 1. Create users table
    const char *sql_users =
        "CREATE TABLE IF NOT EXISTS users ("
        "  username TEXT PRIMARY KEY NOT NULL,"
        "  password TEXT DEFAULT 'password123'"
        ");";

    rc = sqlite3_exec(g_db, sql_users, nullptr, nullptr, &err_msg);
    if (rc != SQLITE_OK) {
        std::cerr << "[Database] Error creating users table: " << (err_msg ? err_msg : "") << "\n";
        if (err_msg) sqlite3_free(err_msg);
        return false;
    }

    // 2. Create messages table
    const char *sql_messages =
        "CREATE TABLE IF NOT EXISTS messages ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  sender TEXT NOT NULL,"
        "  recipient TEXT NOT NULL,"
        "  content TEXT NOT NULL,"
        "  timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,"
        "  is_read INTEGER DEFAULT 0,"
        "  FOREIGN KEY(sender) REFERENCES users(username),"
        "  FOREIGN KEY(recipient) REFERENCES users(username)"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_messages_recipient_read ON messages(recipient, is_read);"
        "CREATE INDEX IF NOT EXISTS idx_messages_pair ON messages(sender, recipient, id);";

    rc = sqlite3_exec(g_db, sql_messages, nullptr, nullptr, &err_msg);
    if (rc != SQLITE_OK) {
        std::cerr << "[Database] Error creating messages table: " << (err_msg ? err_msg : "") << "\n";
        if (err_msg) sqlite3_free(err_msg);
        return false;
    }

    return true;
=======
/**
 * @file db.cpp
 * @brief SQLite implementation of the server message store.
 */
#include "db.h"

#include <sqlite3.h>
#include <sys/stat.h>

#include <iostream>
#include <mutex>

namespace chat {

namespace {

sqlite3 *g_db = nullptr;
std::mutex g_db_mtx;  // serializes every use of g_db

/** RAII wrapper so every prepared statement is finalized on all paths. */
class Statement {
public:
    Statement(sqlite3 *db, const char *sql) {
        if (sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) != SQLITE_OK) stmt_ = nullptr;
    }
    ~Statement() { if (stmt_) sqlite3_finalize(stmt_); }
    Statement(const Statement &) = delete;
    Statement &operator=(const Statement &) = delete;

    bool ok() const { return stmt_ != nullptr; }
    sqlite3_stmt *get() const { return stmt_; }
    void bind(int idx, const std::string &v) {
        sqlite3_bind_text(stmt_, idx, v.c_str(), -1, SQLITE_TRANSIENT);
    }
    void bind(int idx, int64_t v) { sqlite3_bind_int64(stmt_, idx, v); }

private:
    sqlite3_stmt *stmt_{nullptr};
};

std::string column_text(sqlite3_stmt *stmt, int col) {
    const unsigned char *t = sqlite3_column_text(stmt, col);
    return t ? reinterpret_cast<const char *>(t) : "";
}

StoredMessage row_to_message(sqlite3_stmt *stmt) {
    StoredMessage m;
    m.id = sqlite3_column_int64(stmt, 0);
    m.sender = column_text(stmt, 1);
    m.recipient = column_text(stmt, 2);
    m.content = column_text(stmt, 3);
    m.timestamp = column_text(stmt, 4);
    return m;
}

bool exec(const char *sql) {
    char *err = nullptr;
    if (sqlite3_exec(g_db, sql, nullptr, nullptr, &err) != SQLITE_OK) {
        std::cerr << "[database] " << (err ? err : "unknown error") << "\n";
        sqlite3_free(err);
        return false;
    }
    return true;
}

void ensure_parent_dir(const std::string &path) {
    size_t slash = path.find_last_of('/');
    if (slash != std::string::npos && slash > 0) {
        ::mkdir(path.substr(0, slash).c_str(), 0755);
    }
}

}  // namespace

bool db_init(const std::string &db_path) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    if (g_db) return true;

    ensure_parent_dir(db_path);
    if (sqlite3_open(db_path.c_str(), &g_db) != SQLITE_OK) {
        std::cerr << "[database] cannot open " << db_path << ": "
                  << (g_db ? sqlite3_errmsg(g_db) : "unknown error") << "\n";
        sqlite3_close(g_db);
        g_db = nullptr;
        return false;
    }
    sqlite3_busy_timeout(g_db, 5000);

    const bool ok =
        exec("PRAGMA foreign_keys = ON;") &&
        exec("CREATE TABLE IF NOT EXISTS users ("
             "  username TEXT PRIMARY KEY NOT NULL);") &&
        exec("CREATE TABLE IF NOT EXISTS messages ("
             "  id        INTEGER PRIMARY KEY AUTOINCREMENT,"
             "  sender    TEXT NOT NULL REFERENCES users(username),"
             "  recipient TEXT NOT NULL REFERENCES users(username),"
             "  content   TEXT NOT NULL,"
             "  timestamp DATETIME NOT NULL,"
             "  is_read   INTEGER NOT NULL DEFAULT 0);") &&
        exec("CREATE INDEX IF NOT EXISTS idx_unread ON messages(recipient, is_read);") &&
        exec("CREATE INDEX IF NOT EXISTS idx_pair ON messages(sender, recipient, id);");

    if (!ok) {
        sqlite3_close(g_db);
        g_db = nullptr;
    }
    return ok;
>>>>>>> origin/master
}

void db_close() {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    if (g_db) {
        sqlite3_close(g_db);
        g_db = nullptr;
    }
}

<<<<<<< HEAD
bool db_is_valid_user(const std::string &username) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    if (!g_db || username.empty()) return false;

    const char *sql = "SELECT 1 FROM users WHERE username = ?;";
    sqlite3_stmt *stmt = nullptr;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    bool exists = (rc == SQLITE_ROW);

    sqlite3_finalize(stmt);
    return exists;
}

bool db_add_user(const std::string &username, const std::string &password) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    if (!g_db || username.empty()) return false;

    const char *sql = "INSERT OR IGNORE INTO users (username, password) VALUES (?, ?);";
    sqlite3_stmt *stmt = nullptr;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, password.c_str(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return (rc == SQLITE_DONE);
}

bool db_save_message(const std::string &sender, const std::string &recipient, const std::string &content, bool is_read) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    if (!g_db) return false;

    const char *sql = "INSERT INTO messages (sender, recipient, content, is_read) VALUES (?, ?, ?, ?);";
    sqlite3_stmt *stmt = nullptr;

    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, sender.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, recipient.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, content.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, is_read ? 1 : 0);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return (rc == SQLITE_DONE);
}

std::vector<Packet> db_get_unread_messages(const std::string &username) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    std::vector<Packet> unread_packets;
    if (!g_db || username.empty()) return unread_packets;

    // 1. Fetch unread messages
    const char *sql_select =
        "SELECT sender, content, timestamp FROM messages "
        "WHERE recipient = ? AND is_read = 0 "
        "ORDER BY timestamp ASC, id ASC;";

    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(g_db, sql_select, -1, &stmt, nullptr) != SQLITE_OK) {
        return unread_packets;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        const char *sender_text = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        const char *content_text = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));

        std::string sender = sender_text ? sender_text : "";
        std::string content = content_text ? content_text : "";

        Packet pkt = create_packet(
            static_cast<uint16_t>(ResponseType::RESP_UNREAD),
            sender,
            username,
            content
        );
        unread_packets.push_back(pkt);
    }
    sqlite3_finalize(stmt);

    // 2. Mark them as read
    const char *sql_update = "UPDATE messages SET is_read = 1 WHERE recipient = ? AND is_read = 0;";
    if (sqlite3_prepare_v2(g_db, sql_update, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }

    return unread_packets;
}

std::string db_get_conversation(const std::string &user1, const std::string &user2) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    if (!g_db) return "Database not initialized.\n";

    const char *sql =
        "SELECT sender, content, timestamp FROM messages "
        "WHERE (sender = ? AND recipient = ?) OR (sender = ? AND recipient = ?) "
        "ORDER BY timestamp ASC, id ASC;";

    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return "Failed to query message history.\n";
    }

    sqlite3_bind_text(stmt, 1, user1.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, user2.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, user2.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, user1.c_str(), -1, SQLITE_TRANSIENT);

    std::stringstream ss;
    bool has_messages = false;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        has_messages = true;
        const char *sender = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
        const char *content = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
        const char *ts = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));

        ss << "[" << (ts ? ts : "") << "] "
           << (sender ? sender : "") << ": "
           << (content ? content : "") << "\n";
    }

    sqlite3_finalize(stmt);

    if (!has_messages) {
        return "No message history exchanged with " + user2 + ".\n";
    }

    return ss.str();
}

bool db_delete_conversation(const std::string &user1, const std::string &user2) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    if (!g_db) return false;

    const char *sql =
        "DELETE FROM messages "
        "WHERE (sender = ? AND recipient = ?) OR (sender = ? AND recipient = ?);";

    sqlite3_stmt *stmt = nullptr;
    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, user1.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, user2.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, user2.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, user1.c_str(), -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return (rc == SQLITE_DONE);
=======
bool db_add_user(const std::string &username) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    if (!g_db || username.empty()) return false;

    Statement st(g_db, "INSERT OR IGNORE INTO users (username) VALUES (?);");
    if (!st.ok()) return false;
    st.bind(1, username);
    return sqlite3_step(st.get()) == SQLITE_DONE;
}

bool db_save_message(const std::string &sender, const std::string &recipient,
                     const std::string &content, bool delivered) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    if (!g_db) return false;

    Statement st(g_db,
                 "INSERT INTO messages (sender, recipient, content, timestamp, is_read) "
                 "VALUES (?, ?, ?, datetime('now','localtime'), ?);");
    if (!st.ok()) return false;
    st.bind(1, sender);
    st.bind(2, recipient);
    st.bind(3, content);
    st.bind(4, static_cast<int64_t>(delivered ? 1 : 0));
    return sqlite3_step(st.get()) == SQLITE_DONE;
}

std::vector<StoredMessage> db_get_unread_messages(const std::string &username) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    std::vector<StoredMessage> out;
    if (!g_db) return out;

    Statement st(g_db,
                 "SELECT id, sender, recipient, content, timestamp FROM messages "
                 "WHERE recipient = ? AND is_read = 0 ORDER BY id ASC;");
    if (!st.ok()) return out;
    st.bind(1, username);
    while (sqlite3_step(st.get()) == SQLITE_ROW) out.push_back(row_to_message(st.get()));
    return out;
}

bool db_mark_read(const std::vector<int64_t> &ids) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    if (!g_db) return false;
    if (ids.empty()) return true;

    if (!exec("BEGIN;")) return false;
    bool ok = true;
    {
        Statement st(g_db, "UPDATE messages SET is_read = 1 WHERE id = ?;");
        ok = st.ok();
        for (size_t i = 0; ok && i < ids.size(); ++i) {
            st.bind(1, ids[i]);
            ok = sqlite3_step(st.get()) == SQLITE_DONE;
            sqlite3_reset(st.get());
        }
    }
    exec(ok ? "COMMIT;" : "ROLLBACK;");
    return ok;
}

std::vector<StoredMessage> db_get_conversation(const std::string &user1, const std::string &user2) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    std::vector<StoredMessage> out;
    if (!g_db) return out;

    Statement st(g_db,
                 "SELECT id, sender, recipient, content, timestamp FROM messages "
                 "WHERE (sender = ?1 AND recipient = ?2) OR (sender = ?2 AND recipient = ?1) "
                 "ORDER BY id ASC;");
    if (!st.ok()) return out;
    st.bind(1, user1);
    st.bind(2, user2);
    while (sqlite3_step(st.get()) == SQLITE_ROW) out.push_back(row_to_message(st.get()));
    return out;
}

int db_delete_conversation(const std::string &user1, const std::string &user2) {
    std::lock_guard<std::mutex> lock(g_db_mtx);
    if (!g_db) return -1;

    Statement st(g_db,
                 "DELETE FROM messages "
                 "WHERE (sender = ?1 AND recipient = ?2) OR (sender = ?2 AND recipient = ?1);");
    if (!st.ok()) return -1;
    st.bind(1, user1);
    st.bind(2, user2);
    if (sqlite3_step(st.get()) != SQLITE_DONE) return -1;
    return sqlite3_changes(g_db);
>>>>>>> origin/master
}

}  // namespace chat
