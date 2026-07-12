#ifndef MYSQLMANAGER_H
#define MYSQLMANAGER_H

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QDebug>
#include <vector>
#include <utility>
#include "trekroute.h"
#include "guide.h"
#include "permit.h"
#include "bookingdetail.h"
#include "review.h"

    using namespace std;

// Simple pair of (user_id, name) for populating "book as" dropdowns
struct UserRow {
    int userId;
    string name;
    UserRow() {}
    UserRow(int id, string n) : userId(id), name(n) {}
};

class MySqlManager {
private:
    QSqlDatabase db;

    // Your MySQL table uses Easy/Moderate/Hard/Extreme.
    // Your app's UI uses Beginner/Intermediate/Expert.
    string mapDifficulty(string mysqlDifficulty) {
        if (mysqlDifficulty == "Easy")     return "Beginner";
        if (mysqlDifficulty == "Moderate") return "Intermediate";
        if (mysqlDifficulty == "Hard")     return "Expert";
        if (mysqlDifficulty == "Extreme")  return "Expert";
        return "Intermediate";
    }

    // Some MySQL drivers leave an extra "OK" result sitting after a
    // CALL to a stored procedure before the real SELECT result is
    // available. This skips ahead until an actual result set is found.
    void skipToResultSet(QSqlQuery &query) {
        while (!query.isActive() || !query.isSelect()) {
            if (!query.nextResult())
                break;
        }
    }

public:
    MySqlManager() {
        if (QSqlDatabase::contains("qt_sql_default_connection")) {
            db = QSqlDatabase::database("qt_sql_default_connection");
        } else {
            db = QSqlDatabase::addDatabase("QMYSQL");
            db.setHostName("127.0.0.1");
            db.setUserName("root");
            db.setPassword("");          // put your MySQL password here if you set one
            db.setDatabaseName("nepal_trek_planner");
        }
    }

    bool connect() {
        if (!db.isOpen()) {
            if (!db.open()) {
                qDebug() << "MySQL Connection Error:" << db.lastError().text();
                return false;
            }
        }
        return true;
    }

    // ═══════════════════════════════════════════════════════════
    // TREKS — used for Plan a Trek / Budget Calculator
    // ═══════════════════════════════════════════════════════════
    std::vector<TrekRoute> fetchTrekRoutes() {
        std::vector<TrekRoute> routes;
        if (!connect()) return routes;

        QSqlQuery query(
            "SELECT trek_id, name, duration_days, difficulty_level, max_altitude, base_cost FROM Treks"
            );

        while (query.next()) {
            int id            = query.value(0).toInt();
            string name       = query.value(1).toString().toStdString();
            int days          = query.value(2).toInt();
            string diff       = query.value(3).toString().toStdString();
            double altitude   = query.value(4).toDouble();
            double cost       = query.value(5).toDouble();

            vector<string> checkpoints = {"Start Node", "End Node"};
            TrekRoute r(id, name, days, mapDifficulty(diff), altitude, cost,
                        "Autumn/Spring", true, checkpoints);
            routes.push_back(r);
        }
        return routes;
    }

    // ═══════════════════════════════════════════════════════════
    // USERS — for the "book as" dropdown
    // ═══════════════════════════════════════════════════════════
    std::vector<UserRow> fetchUsers() {
        std::vector<UserRow> users;
        if (!connect()) return users;

        QSqlQuery query("SELECT user_id, name FROM Users");
        while (query.next())
            users.push_back(UserRow(query.value(0).toInt(), query.value(1).toString().toStdString()));
        return users;
    }

    // ═══════════════════════════════════════════════════════════
    // GUIDES table
    // ═══════════════════════════════════════════════════════════
    std::vector<Guide> fetchGuides() {
        std::vector<Guide> guides;
        if (!connect()) return guides;

        QSqlQuery query(
            "SELECT guide_id, name, license_number, languages, experience_years, rating, contact FROM Guides"
            );
        while (query.next()) {
            guides.push_back(Guide(
                query.value(0).toInt(),
                query.value(1).toString().toStdString(),
                query.value(2).toString().toStdString(),
                query.value(3).toString().toStdString(),
                query.value(4).toInt(),
                query.value(5).toDouble(),
                query.value(6).toString().toStdString()
                ));
        }
        return guides;
    }

    // ═══════════════════════════════════════════════════════════
    // PERMITS table — filtered by trek
    // ═══════════════════════════════════════════════════════════
    std::vector<Permit> fetchPermits(int trekId) {
        std::vector<Permit> permits;
        if (!connect()) return permits;

        QSqlQuery query;
        query.prepare("SELECT permit_id, trek_id, permit_name, cost, issuing_authority FROM Permits WHERE trek_id = :tid");
        query.bindValue(":tid", trekId);
        query.exec();

        while (query.next()) {
            permits.push_back(Permit(
                query.value(0).toInt(),
                query.value(1).toInt(),
                query.value(2).toString().toStdString(),
                query.value(3).toDouble(),
                query.value(4).toString().toStdString()
                ));
        }
        return permits;
    }

    // Uses fn_total_permit_cost() - a real MySQL FUNCTION call
    double fetchTotalPermitCost(int trekId) {
        if (!connect()) return 0;
        QSqlQuery query;
        query.prepare("SELECT fn_total_permit_cost(:tid)");
        query.bindValue(":tid", trekId);
        query.exec();
        if (query.next())
            return query.value(0).toDouble();
        return 0;
    }

    // ═══════════════════════════════════════════════════════════
    // BOOKINGS — uses View_Booking_Details (a real MySQL VIEW)
    // ═══════════════════════════════════════════════════════════
    std::vector<BookingDetail> fetchBookingDetails() {
        std::vector<BookingDetail> bookings;
        if (!connect()) return bookings;

        QSqlQuery query("SELECT booking_id, user_name, trek_name, region, difficulty_level, "
                        "start_date, num_people, total_cost, status, assigned_guides FROM View_Booking_Details");
        while (query.next()) {
            bookings.push_back(BookingDetail(
                query.value(0).toInt(),
                query.value(1).toString().toStdString(),
                query.value(2).toString().toStdString(),
                query.value(3).toString().toStdString(),
                query.value(4).toString().toStdString(),
                query.value(5).toString().toStdString(),
                query.value(6).toInt(),
                query.value(7).toDouble(),
                query.value(8).toString().toStdString(),
                query.value(9).toString().toStdString()
                ));
        }
        return bookings;
    }

    // Calls the real sp_create_booking() STORED PROCEDURE.
    // Returns {newBookingId, calculatedCost}. newBookingId is -1 on failure.
    pair<int, double> createBooking(int userId, int trekId, QString startDate, int numPeople) {
        if (!connect()) {
            qDebug() << "createBooking: not connected to database";
            return make_pair(-1, 0.0);
        }

        QSqlQuery query;
        query.prepare("CALL sp_create_booking(?, ?, ?, ?)");
        query.addBindValue(userId);
        query.addBindValue(trekId);
        query.addBindValue(startDate);
        query.addBindValue(numPeople);

        if (!query.exec()) {
            qDebug() << "createBooking: exec() failed -" << query.lastError().text();
            return make_pair(-1, 0.0);
        }

        // Drain any remaining result sets from the CALL so the connection
        // is clean before we run our own queries below.
        while (query.nextResult()) {}
        query.finish(); // fully releases the connection for the next queries

        // Don't rely on the stored procedure's own SELECT result - some
        // MySQL driver builds don't expose it reliably through CALL.
        // Fetch the new booking's ID and cost with simple separate queries.
        int newId = -1;
        QSqlQuery idQuery;
        if (!idQuery.exec("SELECT LAST_INSERT_ID()"))
            qDebug() << "createBooking: LAST_INSERT_ID query failed -" << idQuery.lastError().text();
        else if (idQuery.next())
            newId = idQuery.value(0).toInt();

        double cost = 0;
        QSqlQuery costQuery;
        costQuery.prepare("SELECT fn_calculate_total_cost(?, ?)");
        costQuery.addBindValue(trekId);
        costQuery.addBindValue(numPeople);
        if (!costQuery.exec())
            qDebug() << "createBooking: cost query failed -" << costQuery.lastError().text();
        else if (costQuery.next())
            cost = costQuery.value(0).toDouble();

        qDebug() << "createBooking: success - id=" << newId << "cost=" << cost;
        return make_pair(newId, cost);
    }

    // Calls sp_confirm_booking() STORED PROCEDURE
    bool confirmBooking(int bookingId) {
        if (!connect()) return false;
        QSqlQuery query;
        query.prepare("CALL sp_confirm_booking(:bid)");
        query.bindValue(":bid", bookingId);
        return query.exec();
    }

    // Calls sp_cancel_booking() STORED PROCEDURE
    bool cancelBooking(int bookingId) {
        if (!connect()) return false;
        QSqlQuery query;
        query.prepare("CALL sp_cancel_booking(:bid)");
        query.bindValue(":bid", bookingId);
        return query.exec();
    }

    // Calls sp_assign_guide() STORED PROCEDURE
    bool assignGuide(int bookingId, int guideId) {
        if (!connect()) return false;
        QSqlQuery query;
        query.prepare("CALL sp_assign_guide(:bid, :gid)");
        query.bindValue(":bid", bookingId);
        query.bindValue(":gid", guideId);
        return query.exec();
    }

    // ═══════════════════════════════════════════════════════════
    // REVIEWS table
    // ═══════════════════════════════════════════════════════════
    std::vector<Review> fetchReviews(int trekId) {
        std::vector<Review> reviews;
        if (!connect()) return reviews;

        QSqlQuery query;
        query.prepare(
            "SELECT r.review_id, u.name, t.name, r.rating, r.comment, r.reviewed_at "
            "FROM Reviews r "
            "JOIN Users u ON r.user_id = u.user_id "
            "JOIN Treks t ON r.trek_id = t.trek_id "
            "WHERE r.trek_id = :tid"
            );
        query.bindValue(":tid", trekId);
        query.exec();

        while (query.next()) {
            reviews.push_back(Review(
                query.value(0).toInt(),
                query.value(1).toString().toStdString(),
                query.value(2).toString().toStdString(),
                query.value(3).toInt(),
                query.value(4).toString().toStdString(),
                query.value(5).toString().toStdString()
                ));
        }
        return reviews;
    }

    // Adds a review. The database's trg_reviews_before_insert TRIGGER
    // will reject this if the user never booked that trek - errorMessage
    // gets filled with the real MySQL trigger message in that case.
    bool addReview(int userId, int trekId, int rating, QString comment, QString &errorMessage) {
        if (!connect()) {
            errorMessage = "Not connected to database.";
            return false;
        }

        QSqlQuery query;
        query.prepare("INSERT INTO Reviews (user_id, trek_id, rating, comment) VALUES (:uid, :tid, :rating, :comment)");
        query.bindValue(":uid", userId);
        query.bindValue(":tid", trekId);
        query.bindValue(":rating", rating);
        query.bindValue(":comment", comment);

        if (!query.exec()) {
            errorMessage = query.lastError().text(); // will include the trigger's message if blocked
            return false;
        }
        return true;
    }

    // ═══════════════════════════════════════════════════════════
    // LOGIN / SIGN UP - uses the same Users table
    // ═══════════════════════════════════════════════════════════

    // Checks email + password against the Users table.
    // Returns a UserRow with userId = -1 if login failed.
    UserRow authenticateUser(QString email, QString password) {
        if (!connect()) return UserRow(-1, "");

        QSqlQuery query;
        query.prepare("SELECT user_id, name FROM Users WHERE email = :email AND password_hash = :password");
        query.bindValue(":email", email);
        query.bindValue(":password", password);
        query.exec();

        if (query.next())
            return UserRow(query.value(0).toInt(), query.value(1).toString().toStdString());

        return UserRow(-1, "");
    }

    // Creates a new row in Users. Returns the new user_id, or -1 on failure
    // (e.g. that email is already taken - email is UNIQUE in the schema).
    int registerUser(QString name, QString email, QString password, QString &errorMessage) {
        if (!connect()) {
            errorMessage = "Not connected to database.";
            return -1;
        }

        QSqlQuery query;
        query.prepare("INSERT INTO Users (name, email, password_hash) VALUES (:name, :email, :password)");
        query.bindValue(":name", name);
        query.bindValue(":email", email);
        query.bindValue(":password", password);

        if (!query.exec()) {
            errorMessage = query.lastError().text();
            return -1;
        }
        return query.lastInsertId().toInt();
    }
};

#endif // MYSQLMANAGER_H