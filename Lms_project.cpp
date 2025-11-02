#include "crow.h"
#include <mysql/jdbc.h>
#include <memory>
#include <string>
#include <vector>
#include <iostream>
#include <windows.h>

using namespace std;
using namespace sql;

class Database 
{
private:
    Driver* driver;
    unique_ptr<Connection> con;

public:
    Database(const string& uri, const string& user, const string& pwd, const string& schema) 
    {
        try 
        {
            driver = get_driver_instance();
            con.reset(driver->connect(uri, user, pwd));
            con->setSchema(schema);
            cout << "[OK] Connected to database successfully." << endl;
        }
        catch (SQLException& e) 
        {
            cerr << "[Error] Database connection failed: " << e.what() << endl;
            exit(EXIT_FAILURE);
        }
    }

    Connection* getConn() 
    {
        if (!con || con->isClosed()) 
        {
            cerr << "[Warning] MySQL connection lost!" << endl;
        }
        return con.get();
    }
};

struct CORS 
{
    struct context {};
    void before_handle(crow::request&, crow::response& res, context&) 
    {
        res.add_header("Access-Control-Allow-Origin", "*");
        res.add_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.add_header("Access-Control-Allow-Headers", "Content-Type");
    }
    void after_handle(crow::request&, crow::response& res, context&) 
    {
        res.add_header("Access-Control-Allow-Origin", "*");
        res.add_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.add_header("Access-Control-Allow-Headers", "Content-Type");
    }
};

int main() 
{
    crow::App<CORS> app; 

    const string uri = "tcp://127.0.0.1:3306";
    const string user = "root";
    const string password = "Shoaib323446@";
    const string schema = "lms";

    Database db(uri, user, password, schema);

    CROW_ROUTE(app, "/addBook").methods("POST"_method)([&db](const crow::request& req) 
        {
        auto data = crow::json::load(req.body);
        if (!data)
            return crow::response(400, "Invalid JSON");

        string isbn = data["isbn"].s();
        string title = data["title"].s();
        string author = data["author"].s();
        string genres = data["genres"].s();
        int copies = static_cast<int>(data["copies"].i());

        try 
        {
            auto con = db.getConn();
            unique_ptr<PreparedStatement> stmt(con->prepareStatement(
                "INSERT INTO LIBRARY (ISBN, TITLE, AUTHOR, GENRES, COPIES) VALUES (?, ?, ?, ?, ?)"
            ));
            stmt->setString(1, isbn);
            stmt->setString(2, title);
            stmt->setString(3, author);
            stmt->setString(4, genres);
            stmt->setInt(5, copies);
            stmt->execute();
            return crow::response(200, "Book added successfully!");
        }
        catch (SQLException& e) 
        {
            return crow::response(500, string("SQL Error: ") + e.what());
        }
        });

    CROW_ROUTE(app, "/searchBook").methods("GET"_method)([&db](const crow::request& req) 
        {
        const char* qParam = req.url_params.get("q");
        string q = qParam ? qParam : "";
        crow::json::wvalue result;
        result["books"] = crow::json::wvalue::list();

        try 
        {
            auto con = db.getConn();
            unique_ptr<PreparedStatement> pstmt(con->prepareStatement(
                "SELECT ISBN, TITLE, AUTHOR, GENRES, COPIES FROM LIBRARY WHERE LOWER(TITLE) LIKE LOWER(? ) OR ISBN = ? OR LOWER(GENRES) LIKE LOWER(? )"
            ));
            pstmt->setString(1, "%" + q + "%");
            pstmt->setString(2, q);
            pstmt->setString(3, "%" + q + "%");
            unique_ptr<ResultSet> res(pstmt->executeQuery());

            int idx = 0;
            while (res->next()) 
            {
                crow::json::wvalue book;
                book["isbn"] = res->getString("ISBN");
                book["title"] = res->getString("TITLE");
                book["author"] = res->getString("AUTHOR");
                book["genres"] = res->getString("GENRES");
                book["copies"] = res->getInt("COPIES");
                result["books"][idx++] = std::move(book);
            }

            return crow::response(result);
        }
        catch (SQLException& e) {
            return crow::response(500, string("SQL Error: ") + e.what());
        }
        });

    CROW_ROUTE(app, "/allBooks").methods("GET"_method)([&db]() 
        {
        crow::json::wvalue result;
        result["books"] = crow::json::wvalue::list();

        try 
        {
            auto con = db.getConn();
            unique_ptr<Statement> stmt(con->createStatement());
            unique_ptr<ResultSet> res(stmt->executeQuery(
                "SELECT ISBN, TITLE, GENRES, COPIES FROM LIBRARY ORDER BY ISBN"
            ));

            int idx = 0;
            while (res->next()) 
            {
                crow::json::wvalue book;
                book["isbn"] = res->getString("ISBN");
                book["title"] = res->getString("TITLE");
                book["genres"] = res->getString("GENRES");
                book["copies"] = res->getInt("COPIES");
                result["books"][idx++] = std::move(book);
            }

            return crow::response(result);
        }
        catch (SQLException& e) {
            return crow::response(500, string("SQL Error: ") + e.what());
        }
        });

    CROW_ROUTE(app, "/searchInventory").methods("GET"_method)([&db](const crow::request& req) 
        {
        const char* qParam = req.url_params.get("q");
        std::string q = qParam ? qParam : "";
        crow::json::wvalue result;
        result["inventory"] = crow::json::wvalue::list();

        try 
        {
            auto con = db.getConn();
            std::unique_ptr<PreparedStatement> pstmt(con->prepareStatement(
                "SELECT ISBN, TITLE, AUTHOR, GENRES, COPIES "
                "FROM LIBRARY "
                "WHERE LOWER(TITLE) LIKE LOWER(?) "
                "   OR LOWER(AUTHOR) LIKE LOWER(?) "
                "   OR LOWER(GENRES) LIKE LOWER(?) "
                "   OR ISBN = ?"
            ));
            pstmt->setString(1, "%" + q + "%");
            pstmt->setString(2, "%" + q + "%");
            pstmt->setString(3, "%" + q + "%");
            pstmt->setString(4, q);

            std::unique_ptr<ResultSet> res(pstmt->executeQuery());

            int idx = 0;
            while (res->next()) 
            {
                crow::json::wvalue item;
                item["isbn"] = res->getString("ISBN");
                item["title"] = res->getString("TITLE");
                item["author"] = res->getString("AUTHOR");
                item["genres"] = res->getString("GENRES");
                item["copies"] = res->getInt("COPIES");

                result["inventory"][idx++] = std::move(item);
            }

            return crow::response(result);
        }
        catch (SQLException& e) 
        {
            return crow::response(500, std::string("SQL Error: ") + e.what());
        }
        });

    CROW_ROUTE(app, "/issueBook").methods("POST"_method)([&db](const crow::request& req) 
        {
        auto data = crow::json::load(req.body);
        if (!data) return crow::response(400, "Invalid JSON");

        std::string isbn = data["isbn"].s();
        std::string student = data["student"].s();
        int copiesRequested = data["copies"].i();

        if (copiesRequested <= 0) 
        {
            return crow::response(400, "Invalid number of copies requested");
        }

        try 
        {
            auto con = db.getConn();
            std::unique_ptr<PreparedStatement> check(con->prepareStatement(
                "SELECT COPIES FROM LIBRARY WHERE ISBN = ?"
            ));
            check->setString(1, isbn);
            std::unique_ptr<ResultSet> res(check->executeQuery());

            if (!res->next()) 
            {
                return crow::response(404, "Book not found");
            }

            int available = res->getInt("COPIES");
            if (available < copiesRequested) 
            {
                return crow::response(400, "Not enough copies available");
            }

            std::unique_ptr<PreparedStatement> update(con->prepareStatement(
                "UPDATE LIBRARY SET COPIES = COPIES - ? WHERE ISBN = ?"
            ));
            update->setInt(1, copiesRequested);
            update->setString(2, isbn);
            update->execute();

            std::unique_ptr<PreparedStatement> log(con->prepareStatement(
                "INSERT INTO TRANSACTIONS (USER_UID, BOOK_ID, ACTIONS, COPIES) VALUES (?, ?, 'Issue', ?)"
            ));
            log->setString(1, student);
            log->setString(2, isbn);
            log->setInt(3, copiesRequested);
            log->execute();

            crow::json::wvalue response;
            response["status"] = "success";
            response["message"] = "Book issued successfully";
            response["issued_copies"] = copiesRequested;

            return crow::response(200, response);
        }
        catch (const SQLException& e) 
        {
            return crow::response(500, std::string("SQL Error: ") + e.what());
        }
        });

    CROW_ROUTE(app, "/returnBook").methods("POST"_method)([&db](const crow::request& req) 
        {
        auto data = crow::json::load(req.body);
        if (!data) {
            crow::json::wvalue res;
            res["status"] = "error";
            res["message"] = "Invalid JSON format";
            return crow::response(400, res);
        }

        string isbn = data["isbn"].s();
        string student = data["student"].s();
        int copies = data.has("copies") ? data["copies"].i() : 1;

        try 
        {
            auto con = db.getConn();
            unique_ptr<PreparedStatement> update(con->prepareStatement(
                "UPDATE LIBRARY SET COPIES = COPIES + ? WHERE ISBN = ?"
            ));
            update->setInt(1, copies);
            update->setString(2, isbn);
            update->execute();
            unique_ptr<PreparedStatement> log(con->prepareStatement(
                "INSERT INTO TRANSACTIONS (USER_UID, BOOK_ID, ACTIONS, COPIES) VALUES (?, ?, 'Return', ?)"
            ));
            log->setString(1, student);
            log->setString(2, isbn);
            log->setInt(3, copies);
            log->execute();

            crow::json::wvalue res;
            res["status"] = "success";
            res["message"] = "Book returned successfully";
            return crow::response(200, res);
        }
        catch (SQLException& e) {
            crow::json::wvalue err;
            err["status"] = "error";
            err["message"] = string("SQL Error: ") + e.what();
            return crow::response(500, err);
        }
        });

    CROW_ROUTE(app, "/transactionLogs").methods("GET"_method)([&db]() 
        {
        crow::json::wvalue result;
        result["logs"] = crow::json::wvalue::list();

        try 
        {
            auto con = db.getConn();
            unique_ptr<Statement> stmt(con->createStatement());
            unique_ptr<ResultSet> res(stmt->executeQuery(
                "SELECT TXN_ID, USER_UID, BOOK_ID, ACTIONS, TIMESTAMP FROM TRANSACTIONS ORDER BY TIMESTAMP DESC"
            ));

            int idx = 0;
            while (res->next()) 
            {
                crow::json::wvalue log;
                log["txn_id"] = res->getInt("TXN_ID");
                log["student"] = res->getString("USER_UID");
                log["isbn"] = res->getString("BOOK_ID");
                log["action"] = res->getString("ACTIONS");
                log["date"] = res->getString("TIMESTAMP");
                result["logs"][idx++] = std::move(log);
            }

            return crow::response(result);
        }
        catch (SQLException& e) {
            return crow::response(500, string("SQL Error: ") + e.what());
        }
        });

    CROW_ROUTE(app, "/searchLogs").methods("GET"_method)([&db](const crow::request& req) 
        {
        const char* qParam = req.url_params.get("q");
        std::string q = qParam ? qParam : "";
        crow::json::wvalue result;
        result["logs"] = crow::json::wvalue::list();

        try 
        {
            auto con = db.getConn();
            std::unique_ptr<PreparedStatement> pstmt(con->prepareStatement(
                "SELECT UID, BOOK_ID, ISSUE_DATE, RETURN_DATE "
                "FROM LOGS "
                "WHERE LOWER(UID) LIKE LOWER(?) "
                "   OR LOWER(BOOK_ID) LIKE LOWER(?) "
                "   OR DATE(ISSUE_DATE) LIKE ? "
                "   OR DATE(RETURN_DATE) LIKE ?"
            ));
            pstmt->setString(1, "%" + q + "%");
            pstmt->setString(2, "%" + q + "%");
            pstmt->setString(3, "%" + q + "%");
            pstmt->setString(4, "%" + q + "%");

            std::unique_ptr<ResultSet> res(pstmt->executeQuery());

            int idx = 0;
            while (res->next()) 
            {
                crow::json::wvalue log;
                log["uid"] = res->getString("UID");
                log["book_id"] = res->getString("BOOK_ID");
                log["issue_date"] = res->getString("ISSUE_DATE");
                log["return_date"] = res->getString("RETURN_DATE");

                result["logs"][idx++] = std::move(log);
            }

            return crow::response(result);
        }
        catch (SQLException& e) 
        {
            return crow::response(500, std::string("SQL Error: ") + e.what());
        }
        });

    cout << "[SERVER] Running on http://127.0.0.1:18080 ..." << endl;
    app.port(18080).multithreaded().run();
    return 0;
}
