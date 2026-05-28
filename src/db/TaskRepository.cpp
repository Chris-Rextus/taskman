// src/db/TaskRepository.cpp

#include "TaskRepository.h"

#include <QDate>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

// Helpers ──────────────────────────────────────────────────────────

static QString scopeToStr(Scope s) {
    switch (s) {
        case Scope::Today:   return "today";
        case Scope::Week:    return "week";
        case Scope::Month:   return "month";
        case Scope::Year:    return "year";
        case Scope::Someday: return "someday";
    }
    return "today";
}

static Scope strToScope(const QString& s) {
    if (s == "week")    return Scope::Week;
    if (s == "month")   return Scope::Month;
    if (s == "year")    return Scope::Year;
    if (s == "someday") return Scope::Someday;
    return Scope::Today;
}

static Status resolveStatus(const QString& stored, const QString& due_date) {
    if (stored == "done") return Status::Done;
    if (stored == "late") return Status::Late;
    if (!due_date.isEmpty()) {
        QDate due = QDate::fromString(due_date, Qt::ISODate);
        if (due.isValid() && due < QDate::currentDate())
            return Status::Late;
    }
    return Status::Pending;
}

static Task rowToTask(QSqlQuery& q) {
    Task t;
    t.id          = q.value("id").toInt();
    t.title       = q.value("title").toString().toStdString();
    t.description = q.value("description").toString().toStdString();
    t.scope       = strToScope(q.value("scope").toString());
    t.due_date    = q.value("due_date").toString().toStdString();
    t.created_at  = q.value("created_at").toString().toStdString();
    t.updated_at  = q.value("updated_at").toString().toStdString();
    t.status      = resolveStatus(q.value("status").toString(),
                                  q.value("due_date").toString());
    return t;
}

void TaskRepository::refreshPeriods(const QDate& date) {
    Q_UNUSED(date)
    for (auto& type : {"day", "week", "month", "year"})
        rebuildPeriods(type);
}

// Public Interface ──────────────────────────────────────────────────────────

std::vector<Task> TaskRepository::getByScope(Scope scope) {
    std::vector<Task> tasks;
    QDate today = QDate::currentDate();

    QString fromStr, toStr;

    if (scope == Scope::Someday) {
        QSqlQuery q;
        q.prepare("SELECT * FROM tasks WHERE scope = 'someday' ORDER BY id ASC");
        if (!q.exec()) {
            qWarning("getByScope failed: %s", qPrintable(q.lastError().text()));
            return tasks;
        }
        while (q.next()) tasks.push_back(rowToTask(q));
        return tasks;
    }

    // compute date range for scope
    if (scope == Scope::Today) {
        fromStr = toStr = today.toString(Qt::ISODate);
    } else if (scope == Scope::Week) {
        QDate mon = today.addDays(-(today.dayOfWeek() - 1));
        fromStr = mon.toString(Qt::ISODate);
        toStr   = mon.addDays(6).toString(Qt::ISODate);
    } else if (scope == Scope::Month) {
        fromStr = QDate(today.year(), today.month(), 1).toString(Qt::ISODate);
        toStr   = QDate(today.year(), today.month(),
                        today.daysInMonth()).toString(Qt::ISODate);
    } else if (scope == Scope::Year) {
        fromStr = QDate(today.year(), 1,  1).toString(Qt::ISODate);
        toStr   = QDate(today.year(), 12, 31).toString(Qt::ISODate);
    }

    // query scoped tasks for this period
    QSqlQuery q1;
    q1.prepare(R"(
        SELECT * FROM tasks
        WHERE scope = :scope
          AND due_date >= :from
          AND due_date <= :to
        ORDER BY id ASC
    )");
    q1.bindValue(":scope", scopeToStr(scope));
    q1.bindValue(":from",  fromStr);
    q1.bindValue(":to",    toStr);
    if (!q1.exec()) {
        qWarning("getByScope q1 failed: %s", qPrintable(q1.lastError().text()));
        return tasks;
    }
    while (q1.next()) tasks.push_back(rowToTask(q1));

    // also inject Someday tasks scheduled for this period
    QSqlQuery q2;
    q2.prepare(R"(
        SELECT * FROM tasks
        WHERE scope = 'someday'
          AND due_date != ''
          AND due_date >= :from
          AND due_date <= :to
        ORDER BY id ASC
    )");
    q2.bindValue(":from", fromStr);
    q2.bindValue(":to",   toStr);
    if (!q2.exec()) {
        qWarning("getByScope q2 failed: %s", qPrintable(q2.lastError().text()));
        return tasks;
    }
    while (q2.next()) tasks.push_back(rowToTask(q2));

    // sort: pending/late first, done last, stable within groups by id
    std::stable_sort(tasks.begin(), tasks.end(), [](const Task& a, const Task& b) {
        auto rank = [](const Task& t) {
            if (t.status == Status::Done) return 2;
            if (t.status == Status::Late) return 0;
            return 1;
        };
        return rank(a) < rank(b);
    });

    return tasks;
}

bool TaskRepository::create(Task& task) {
    // Auto-assign due_date from scope if not explicitly set
    if (task.due_date.empty()) {
        QDate today = QDate::currentDate();
        switch (task.scope) {
            case Scope::Today:
                task.due_date = today.toString(Qt::ISODate).toStdString();
                break;
            case Scope::Week: {
                QDate sun = today.addDays(7 - today.dayOfWeek());
                task.due_date = sun.toString(Qt::ISODate).toStdString();
                break;
            }
            case Scope::Month: {
                QDate last = QDate(today.year(), today.month(), today.daysInMonth());
                task.due_date = last.toString(Qt::ISODate).toStdString();
                break;
            }
            case Scope::Year: {
                QDate dec31 = QDate(today.year(), 12, 31);
                task.due_date = dec31.toString(Qt::ISODate).toStdString();
                break;
            }
            case Scope::Someday:
                break; // no deadline
        }
    }

    QSqlQuery q;
    q.prepare(R"(
        INSERT INTO tasks (title, description, scope, due_date, status, created_at, updated_at)
        VALUES (:title, :description, :scope, :due_date, :status, :created_at, :updated_at)
    )");
    q.bindValue(":title",       QString::fromStdString(task.title));
    q.bindValue(":description", QString::fromStdString(task.description));
    q.bindValue(":scope",       scopeToStr(task.scope));
    q.bindValue(":due_date",    QString::fromStdString(task.due_date));
    q.bindValue(":status",      "pending");
    q.bindValue(":created_at",  QString::fromStdString(task.created_at));
    q.bindValue(":updated_at",  QString::fromStdString(task.updated_at));

    if (!q.exec()) {
        qWarning("create failed: %s", qPrintable(q.lastError().text()));
        return false;
    }
    task.id = q.lastInsertId().toInt();
    refreshPeriods(QDate::currentDate());
    return true;
}

bool TaskRepository::update(const Task& task) {
    std::string due = task.due_date;
    if (due.empty()) {
        QDate today = QDate::currentDate();
        switch (task.scope) {
            case Scope::Today:
                due = today.toString(Qt::ISODate).toStdString();
                break;
            case Scope::Week: {
                QDate sun = today.addDays(7 - today.dayOfWeek());
                due = sun.toString(Qt::ISODate).toStdString();
                break;
            }
            case Scope::Month: {
                QDate last = QDate(today.year(), today.month(), today.daysInMonth());
                due = last.toString(Qt::ISODate).toStdString();
                break;
            }
            case Scope::Year: {
                QDate dec31 = QDate(today.year(), 12, 31);
                due = dec31.toString(Qt::ISODate).toStdString();
                break;
            }
            case Scope::Someday:
                break;
        }
    }

    QSqlQuery q;
    q.prepare(R"(
        UPDATE tasks
        SET title       = :title,
            description = :description,
            scope       = :scope,
            due_date    = :due_date,
            status      = :status,
            updated_at  = :updated_at
        WHERE id = :id
    )");
    q.bindValue(":title",       QString::fromStdString(task.title));
    q.bindValue(":description", QString::fromStdString(task.description));
    q.bindValue(":scope",       scopeToStr(task.scope));
    q.bindValue(":due_date",    QString::fromStdString(due));
    q.bindValue(":status",      task.status == Status::Done ? "done"
                              : task.status == Status::Late ? "late" : "pending");
    q.bindValue(":updated_at",  QString::fromStdString(task.updated_at));
    q.bindValue(":id",          task.id);

    if (!q.exec()) {
        qWarning("update failed: %s", qPrintable(q.lastError().text()));
        return false;
    }
    refreshPeriods(QDate::currentDate());
    return true;
}


bool TaskRepository::remove(int id) {
    QSqlQuery q;
    q.prepare("DELETE FROM tasks WHERE id = :id");
    q.bindValue(":id", id);
    if (!q.exec()) {
        qWarning("remove failed: %s", qPrintable(q.lastError().text()));
        return false;
    }
    refreshPeriods(QDate::currentDate());
    return true;
}

bool TaskRepository::markDone(int id) {
    QSqlQuery q;
    q.prepare(R"(
        UPDATE tasks
        SET status     = 'done',
            updated_at = datetime('now')
        WHERE id = :id
    )");
    q.bindValue(":id", id);
    if (!q.exec()) {
        qWarning("markDone failed: %s", qPrintable(q.lastError().text()));
        return false;
    }
    refreshPeriods(QDate::currentDate());
    return true;
}

std::vector<Task> TaskRepository::getByDateRange(const std::string& from,
                                                   const std::string& to) {
    std::vector<Task> tasks;
    QSqlQuery q;
    q.prepare(R"(
        SELECT * FROM tasks
        WHERE date(created_at) >= :from
          AND date(created_at) <= :to
        ORDER BY created_at DESC
    )");
    q.bindValue(":from", QString::fromStdString(from));
    q.bindValue(":to",   QString::fromStdString(to));
    if (!q.exec()) {
        qWarning("getByDateRange failed: %s", qPrintable(q.lastError().text()));
        return tasks;
    }
    while (q.next())
        tasks.push_back(rowToTask(q));
    return tasks;
}

std::vector<Task> TaskRepository::getAll() {
    std::vector<Task> tasks;
    QSqlQuery q;
    q.prepare("SELECT * FROM tasks ORDER BY created_at DESC");
    if (!q.exec()) {
        qWarning("getAll failed: %s", qPrintable(q.lastError().text()));
        return tasks;
    }
    while (q.next())
        tasks.push_back(rowToTask(q));
    return tasks;
}

bool TaskRepository::clearAll() {
    QSqlQuery q;
    if (!q.exec("DELETE FROM tasks")) {
        qWarning("clearAll failed: %s", qPrintable(q.lastError().text()));
        return false;
    }
    refreshPeriods(QDate::currentDate());
    return true;
}

void TaskRepository::flushLateStatuses() {
    QSqlQuery q;
    q.prepare(R"(
        UPDATE tasks
        SET status = 'late',
            updated_at = datetime('now')
        WHERE status = 'pending'
          AND due_date != ''
          AND due_date < date('now')
    )");
    if (!q.exec())
        qWarning("flushLateStatuses failed: %s", qPrintable(q.lastError().text()));
    else
        refreshPeriods(QDate::currentDate());
}

static QString periodKeyForDate(const QString& type, const QDate& d) {
    if (type == "day")   return d.toString("yyyy-MM-dd");
    if (type == "week")  return QString("%1-W%2").arg(d.year()).arg(d.weekNumber(), 2, 10, QChar('0'));
    if (type == "month") return d.toString("yyyy-MM");
    if (type == "year")  return QString::number(d.year());
    return "";
}

static QString labelForPeriod(const QString& type, const QDate& d) {
    if (type == "day")   return d.toString("dddd, MMMM d yyyy");
    if (type == "month") return d.toString("MMMM yyyy");
    if (type == "year")  return QString::number(d.year());
    if (type == "week") {
        QDate mon = d.addDays(-(d.dayOfWeek() - 1));
        QDate sun = mon.addDays(6);
        QString range = (mon.month() == sun.month())
            ? mon.toString("MMM d") + " – " + sun.toString("d, yyyy")
            : mon.toString("MMM d") + " – " + sun.toString("MMM d, yyyy");
        return "Week " + QString::number(d.weekNumber()) + "  ·  " + range;
    }
    return "";
}

static QPair<QDate,QDate> dateRangeForPeriod(const QString& type, const QDate& d) {
    if (type == "day")
        return {d, d};
    if (type == "week") {
        QDate mon = d.addDays(-(d.dayOfWeek() - 1));
        return {mon, mon.addDays(6)};
    }
    if (type == "month")
        return {QDate(d.year(), d.month(), 1),
                QDate(d.year(), d.month(), d.daysInMonth())};
    if (type == "year")
        return {QDate(d.year(), 1, 1), QDate(d.year(), 12, 31)};
    return {d, d};
}

void TaskRepository::rebuildPeriods(const QString& type) {
    // Collect all distinct period keys from tasks
    QSqlQuery all;
    all.prepare("SELECT created_at, status FROM tasks");
    if (!all.exec()) return;

    QMap<QString, PeriodRecord> map;

    while (all.next()) {
        QString created = all.value("created_at").toString().left(10);
        QString stored  = all.value("status").toString();
        QDate d = QDate::fromString(created, Qt::ISODate);
        if (!d.isValid()) continue;

        QString key = periodKeyForDate(type, d);
        if (!map.contains(key)) {
            auto [from, to] = dateRangeForPeriod(type, d);
            PeriodRecord r;
            r.type       = type;
            r.period_key = key;
            r.label      = labelForPeriod(type, d);
            r.date_from  = from.toString(Qt::ISODate);
            r.date_to    = to.toString(Qt::ISODate);
            map[key]     = r;
        }

        map[key].total++;
        if      (stored == "done") map[key].done++;
        else if (stored == "late") map[key].late++;
        else                       map[key].pending++;
    }

    // Upsert all records
    for (auto& r : map) {
        QSqlQuery q;
        q.prepare(R"(
            INSERT INTO periods (type, period_key, label, date_from, date_to,
                                 total, done, late, pending)
            VALUES (:type, :key, :label, :from, :to, :total, :done, :late, :pending)
            ON CONFLICT(type, period_key) DO UPDATE SET
                label   = excluded.label,
                total   = excluded.total,
                done    = excluded.done,
                late    = excluded.late,
                pending = excluded.pending
        )");
        q.bindValue(":type",    r.type);
        q.bindValue(":key",     r.period_key);
        q.bindValue(":label",   r.label);
        q.bindValue(":from",    r.date_from);
        q.bindValue(":to",      r.date_to);
        q.bindValue(":total",   r.total);
        q.bindValue(":done",    r.done);
        q.bindValue(":late",    r.late);
        q.bindValue(":pending", r.pending);
        q.exec();
    }
}

std::vector<PeriodRecord> TaskRepository::getPeriods(const QString& type) {
    std::vector<PeriodRecord> out;
    QSqlQuery q;
    q.prepare(R"(
        SELECT * FROM periods
        WHERE type = :type
        ORDER BY period_key DESC
    )");
    q.bindValue(":type", type);
    if (!q.exec()) return out;
    while (q.next()) {
        PeriodRecord r;
        r.id         = q.value("id").toInt();
        r.type       = q.value("type").toString();
        r.period_key = q.value("period_key").toString();
        r.label      = q.value("label").toString();
        r.date_from  = q.value("date_from").toString();
        r.date_to    = q.value("date_to").toString();
        r.total      = q.value("total").toInt();
        r.done       = q.value("done").toInt();
        r.late       = q.value("late").toInt();
        r.pending    = q.value("pending").toInt();
        out.push_back(r);
    }
    return out;
}

std::vector<Task> TaskRepository::getTasksForPeriod(const PeriodRecord& period) {
    std::vector<Task> tasks;
    QSqlQuery q;
    q.prepare(R"(
        SELECT * FROM tasks
        WHERE created_at >= :from
          AND created_at <= :to || 'T23:59:59'
        ORDER BY created_at ASC
    )");
    q.bindValue(":from", period.date_from);
    q.bindValue(":to",   period.date_to);
    if (!q.exec()) return tasks;
    while (q.next())
        tasks.push_back(rowToTask(q));
    return tasks;
}