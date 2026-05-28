// src/db/Database.cpp

#include "Database.h"

#include <QDir>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QString>

QString Database::resolvePath() {
    QString base = qEnvironmentVariable("XDG_DATA_HOME");
    if (base.isEmpty())
        base = QDir::homePath() + "/.local/share";
    return base + "/taskman";
}

bool Database::init() {
    
    QString dir = resolvePath();

    if(!QDir().mkpath(dir)) {
        qCritical("taskman: cannot create data directory: %s", qPrintable(dir));
        return false;
    }

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(dir + "/tasks.db");

    if(!db.open()){
        qCritical("taskman: cannot open database: %s",
                  qPrintable(db.lastError().text()));
        return false;
    }

    QSqlQuery q;

    const bool ok = q.exec(R"(
        CREATE TABLE IF NOT EXISTS tasks (
            id          INTEGER PRIMARY KEY AUTOINCREMENT,
            title       TEXT    NOT NULL,
            description TEXT    NOT NULL DEFAULT '',
            scope       TEXT    NOT NULL,
            due_date    TEXT    NOT NULL DEFAULT '',
            status      TEXT    NOT NULL DEFAULT 'pending',
            created_at  TEXT    NOT NULL,
            updated_at  TEXT    NOT NULL
        )
    )");

    QSqlQuery q2;
    q2.exec(R"(
        CREATE TABLE IF NOT EXISTS periods (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            type       TEXT NOT NULL,
            period_key TEXT NOT NULL,
            label      TEXT NOT NULL,
            date_from  TEXT NOT NULL,
            date_to    TEXT NOT NULL,
            total      INTEGER NOT NULL DEFAULT 0,
            done       INTEGER NOT NULL DEFAULT 0,
            late       INTEGER NOT NULL DEFAULT 0,
            pending    INTEGER NOT NULL DEFAULT 0,
            UNIQUE(type, period_key)
        )
    )");

    QSqlQuery q3;
    q3.exec(R"(
        CREATE TABLE IF NOT EXISTS notes (
            id          INTEGER PRIMARY KEY AUTOINCREMENT,
            title       TEXT    NOT NULL,
            body        TEXT    NOT NULL DEFAULT '',
            created_at  TEXT    NOT NULL,
            updated_at  TEXT    NOT NULL
        )
    )");

    if(!ok){
        qCritical("taskman: schema init failed %s",
        qPrintable(q.lastError().text()));
    }

    return ok;
}




