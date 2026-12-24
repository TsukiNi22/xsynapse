/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 24/12/2026 by @author TsukiNi

File Name:
##  @file Database.hpp

File Description:
##  Owners of an SQLite connection and of its statements
\**************************************************************/

#ifndef DATABASE_H
    #define DATABASE_H

    //----------------------------------------------------------------//
    /* INCLUDE */

    #define _Attribute
    #include <utils/utils.hpp>  // _nodiscard
    #include <string_view>      // std::string_view
    #include <filesystem>       // std::filesystem::path
    #include <cstdint>          // std::int64_t
    #include <memory>           // std::unique_ptr
    #include <string>           // std::string

struct sqlite3;
struct sqlite3_stmt;

    //----------------------------------------------------------------//
    /* CLASS */

namespace xsynapse::index { // namespace start

// Parameters are numbered from 1, columns from 0
class Statement {
    private:
        struct Finalize {
            void operator()(sqlite3_stmt* statement) const noexcept;
        };
        std::unique_ptr<sqlite3_stmt, Finalize> _statement;

    public:

        // ---------- Pre-Function -------- //

        xsynapse::index::Statement& bind(const int at, std::string_view text);
        xsynapse::index::Statement& bind(const int at, const std::int64_t value);
        xsynapse::index::Statement& bindBlob(const int at, std::string_view bytes);
        _nodiscard bool step(void); // true: a row. Throws Read
        void run(void); // every step, rows ignored
        void reset(void); // parameters kept
        /* getter */
        _nodiscard std::string text(const int column) const; // text or bytes of a blob
        _nodiscard std::int64_t integer(const int column) const;
        _nodiscard double real(const int column) const;

        // ---------- Constructor --------- //

        explicit Statement(sqlite3_stmt* statement);
};

class Database {
    private:
        struct Close {
            void operator()(sqlite3* database) const noexcept;
        };
        std::unique_ptr<sqlite3, Close> _database;

    public:

        // ---------- Pre-Function -------- //

        void execute(const std::string& sql); // one or several statements. Throws Write
        _nodiscard xsynapse::index::Statement prepare(std::string_view sql) const; // throws Parser
        _nodiscard std::int64_t lastRow(void) const;

        // ---------- Constructor --------- //

        explicit Database(const std::filesystem::path& file); // made when missing. Throws Read
};

// Rolled back when left without commit()
class Transaction {
    private:
        xsynapse::index::Database& _database;
        bool _done = false;

    public:

        // ---------- Pre-Function -------- //

        void commit(void);

        // ---------- Constructor --------- //

        explicit Transaction(xsynapse::index::Database& database);
        Transaction(const xsynapse::index::Transaction&) = delete;
        xsynapse::index::Transaction& operator=(const xsynapse::index::Transaction&) = delete;

        // ---------- Destructor ---------- //

        ~Transaction();
};

} // namespace end

#endif /* DATABASE_H */
