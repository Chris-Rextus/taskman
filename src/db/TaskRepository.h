// src/db/TaskRepository.h

#pragma once
#include "model/Task.h"

#include <QDate>
#include <QString>
#include <string>
#include <vector>

struct PeriodRecord {
    int     id         = 0;
    QString type;
    QString period_key;
    QString label;
    QString date_from;
    QString date_to;
    int     total      = 0;
    int     done       = 0;
    int     late       = 0;
    int     pending    = 0;
    double  rate() const {
        return total > 0 ? (double)done / total * 100.0 : 0.0;
    }
};

class TaskRepository {
public:
    std::vector<Task> getByScope(Scope scope);
    bool create(Task& task);
    bool update(const Task& task);
    bool remove(int id);
    bool markDone(int id);

    std::vector<Task> getByDateRange(const std::string& from, const std::string& to);
    std::vector<Task> getAll();
    bool clearAll();
    void flushLateStatuses();

    void rebuildPeriods(const QString& type);
    std::vector<PeriodRecord> getPeriods(const QString& type);
    std::vector<Task> getTasksForPeriod(const PeriodRecord& period);

private:
    void refreshPeriods(const QDate& date);
};