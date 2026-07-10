#ifndef MYSQLMANAGER_H
#define MYSQLMANAGER_H

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>
#include <QDebug>
#include <vector>
#include "trekroute.h"

class MySqlManager {
private:
    QSqlDatabase db;

public:
    MySqlManager() {
        // Automatically check if the connection block already exists
        if (QSqlDatabase::contains("qt_sql_default_connection")) {
            db = QSqlDatabase::database("qt_sql_default_connection");
        } else {
            db = QSqlDatabase::addDatabase("QMYSQL");
            db.setHostName("127.0.0.1"); // Using local loopback IP
            db.setUserName("root");
            db.setPassword("");          // Blank based on your terminal setup
            db.setDatabaseName("nepal_trek_planner");
        }
    }

    bool connect() {
        if (!db.isOpen()) {
            if (!db.open()) {
                qDebug() << "❌ MySQL Connection Error:" << db.lastError().text();
                return false;
            }
        }
        return true;
    }

    // Dynamic database fetch to replace hardcoded ==+
    std::vector<TrekRoute> loadTreksFromDB() {
        std::vector<TrekRoute> routes;
        if (!connect()) return routes;

        // Uses your exact column names from your imported .sql schema file
        QSqlQuery query("SELECT trek_id, name, duration_days, difficulty_level, max_altitude, base_cost FROM Treks");

        while (query.next()) {
            int id = query.value(0).toInt();
            string name = query.value(1).toString().toStdString();
            int days = query.value(2).toInt();
            string diff = query.value(3).toString().toStdString();
            double altitude = query.value(4).toDouble();
            double cost = query.value(5).toDouble();

            // Match your exact TrekRoute constructor exactly
            vector<string> checkpoints = {"Start Node", "End Node"};
            TrekRoute r(id, name, days, diff, altitude, cost, "Autumn/Spring", true, checkpoints);

            routes.push_back(r);
        }
        return routes;
    }
};

#endif // MYSQLMANAGER_H
