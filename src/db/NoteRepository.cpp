// src/db/NoteRepository.cpp

#include "NoteRepository.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

static Note rowToNote(QSqlQuery& q) {
    Note n;
    n.id         = q.value("id").toInt();
    n.title      = q.value("title").toString().toStdString();
    n.body       = q.value("body").toString().toStdString();
    n.created_at = q.value("created_at").toString().toStdString();
    n.updated_at = q.value("updated_at").toString().toStdString();
    return n;
}

std::vector<Note> NoteRepository::getAll() {
    std::vector<Note> notes;
    QSqlQuery q;
    q.prepare("SELECT * FROM notes ORDER BY updated_at DESC");
    if (!q.exec()) {
        qWarning("NoteRepository::getAll failed: %s",
                 qPrintable(q.lastError().text()));
        return notes;
    }
    while (q.next())
        notes.push_back(rowToNote(q));
    return notes;
}

bool NoteRepository::create(Note& note) {
    QSqlQuery q;
    q.prepare(R"(
        INSERT INTO notes (title, body, created_at, updated_at)
        VALUES (:title, :body, :created_at, :updated_at)
    )");
    q.bindValue(":title",      QString::fromStdString(note.title));
    q.bindValue(":body",       QString::fromStdString(note.body));
    q.bindValue(":created_at", QString::fromStdString(note.created_at));
    q.bindValue(":updated_at", QString::fromStdString(note.updated_at));
    if (!q.exec()) {
        qWarning("NoteRepository::create failed: %s",
                 qPrintable(q.lastError().text()));
        return false;
    }
    note.id = q.lastInsertId().toInt();
    return true;
}

bool NoteRepository::update(const Note& note) {
    QSqlQuery q;
    q.prepare(R"(
        UPDATE notes
        SET title      = :title,
            body       = :body,
            updated_at = :updated_at
        WHERE id = :id
    )");
    q.bindValue(":title",      QString::fromStdString(note.title));
    q.bindValue(":body",       QString::fromStdString(note.body));
    q.bindValue(":updated_at", QString::fromStdString(note.updated_at));
    q.bindValue(":id",         note.id);
    if (!q.exec()) {
        qWarning("NoteRepository::update failed: %s",
                 qPrintable(q.lastError().text()));
        return false;
    }
    return true;
}

bool NoteRepository::remove(int id) {
    QSqlQuery q;
    q.prepare("DELETE FROM notes WHERE id = :id");
    q.bindValue(":id", id);
    if (!q.exec()) {
        qWarning("NoteRepository::remove failed: %s",
                 qPrintable(q.lastError().text()));
        return false;
    }
    return true;
}