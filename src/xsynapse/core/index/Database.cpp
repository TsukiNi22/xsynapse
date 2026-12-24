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
##  @file Database.cpp

File Description:
##  Calls of SQLite
\**************************************************************/

// xstyle: ignore-file CPP-SINGLE-STATEMENT
// The one-liners stay here: the header does not include sqlite3.h
#define _Exception
#include <utils/utils.hpp>
#include "xsynapse/core/index/Database.hpp"
#include "xsynapse/core/vault/places.hpp"
#include <sqlite3.h>

static constexpr int BUSY_MILLISECONDS = 5000; // the command line, the window and the server share the file

static void fail(const utils::exception::InternalCode code, sqlite3* database)
{
    throw utils::exception::ErrorException(code, std::string("index: ") + sqlite3_errmsg(database));
}

void xsynapse::index::Statement::Finalize::operator()(sqlite3_stmt* statement) const noexcept
{
    (void)sqlite3_finalize(statement);
}

xsynapse::index::Statement& xsynapse::index::Statement::bind(const int at, std::string_view text)
{
    // A null pointer would bind NULL, not the empty text
    const char* data = text.data() == nullptr ? "" : text.data();

    if (sqlite3_bind_text64(this->_statement.get(), at, data, text.size(), SQLITE_TRANSIENT, SQLITE_UTF8) != SQLITE_OK)
        fail(utils::exception::InternalCode::InvalidArgument, sqlite3_db_handle(this->_statement.get()));
    return *this;
}

xsynapse::index::Statement& xsynapse::index::Statement::bind(const int at, const std::int64_t value)
{
    if (sqlite3_bind_int64(this->_statement.get(), at, value) != SQLITE_OK)
        fail(utils::exception::InternalCode::InvalidArgument, sqlite3_db_handle(this->_statement.get()));
    return *this;
}

xsynapse::index::Statement& xsynapse::index::Statement::bindBlob(const int at, std::string_view bytes)
{
    const char* data = bytes.data() == nullptr ? "" : bytes.data();

    if (sqlite3_bind_blob64(this->_statement.get(), at, data, bytes.size(), SQLITE_TRANSIENT) != SQLITE_OK)
        fail(utils::exception::InternalCode::InvalidArgument, sqlite3_db_handle(this->_statement.get()));
    return *this;
}

bool xsynapse::index::Statement::step(void)
{
    const int result = sqlite3_step(this->_statement.get());

    if (result == SQLITE_ROW) return true;
    if (result != SQLITE_DONE) fail(utils::exception::InternalCode::Read, sqlite3_db_handle(this->_statement.get()));
    return false;
}

void xsynapse::index::Statement::run(void)
{
    while (this->step());
    this->reset();
}

void xsynapse::index::Statement::reset(void)
{
    (void)sqlite3_reset(this->_statement.get());
}

std::string xsynapse::index::Statement::text(const int column) const
{
    const void* data = sqlite3_column_blob(this->_statement.get(), column);
    const int size = sqlite3_column_bytes(this->_statement.get(), column);

    return data == nullptr ? std::string() : std::string(static_cast<const char*>(data), static_cast<std::size_t>(size));
}

std::int64_t xsynapse::index::Statement::integer(const int column) const
{
    return sqlite3_column_int64(this->_statement.get(), column);
}

double xsynapse::index::Statement::real(const int column) const
{
    return sqlite3_column_double(this->_statement.get(), column);
}

xsynapse::index::Statement::Statement(sqlite3_stmt* statement)
: _statement{statement}
{
    /* Nothing */
}

void xsynapse::index::Database::Close::operator()(sqlite3* database) const noexcept
{
    (void)sqlite3_close_v2(database);
}

void xsynapse::index::Database::execute(const std::string& sql)
{
    if (sqlite3_exec(this->_database.get(), sql.c_str(), nullptr, nullptr, nullptr) != SQLITE_OK)
        fail(utils::exception::InternalCode::Write, this->_database.get());
}

xsynapse::index::Statement xsynapse::index::Database::prepare(std::string_view sql) const
{
    sqlite3_stmt* statement = nullptr;

    if (sqlite3_prepare_v2(this->_database.get(), sql.data(), static_cast<int>(sql.size()), &statement, nullptr) != SQLITE_OK)
        fail(utils::exception::InternalCode::Parser, this->_database.get());
    return xsynapse::index::Statement(statement);
}

std::int64_t xsynapse::index::Database::lastRow(void) const
{
    return sqlite3_last_insert_rowid(this->_database.get());
}

xsynapse::index::Database::Database(const std::filesystem::path& file)
: _database{nullptr}
{
    sqlite3* database = nullptr;
    const std::string name = xsynapse::vault::utf8(file);
    const int result = sqlite3_open_v2(name.c_str(), &database, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);

    this->_database.reset(database);
    if (result != SQLITE_OK) fail(utils::exception::InternalCode::Read, database);
    (void)sqlite3_busy_timeout(database, BUSY_MILLISECONDS);
}

void xsynapse::index::Transaction::commit(void)
{
    this->_database.execute("COMMIT");
    this->_done = true;
}

xsynapse::index::Transaction::Transaction(xsynapse::index::Database& database)
: _database{database}
{
    this->_database.execute("BEGIN IMMEDIATE");
}

xsynapse::index::Transaction::~Transaction()
{
    if (this->_done) return;
    try {
        this->_database.execute("ROLLBACK");
    } catch (const utils::exception::IException&) {
        // Already rolled back by SQLite, or the connection is lost: nothing left to undo
    }
}
