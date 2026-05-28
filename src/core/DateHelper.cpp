// src/core/DateHelper.cpp

#include "DateHelper.h"

#include <QDateTime>

std::optional<DateRange> DateHelper::rangeForScope(Scope scope) {
    QDate t = QDate::currentDate();
    switch (scope) {
        case Scope::Today:
            return DateRange{ t, t };
        case Scope::Week: {
            // Qt: dayOfWeek() 1=Mon … 7=Sun
            QDate mon = t.addDays(-(t.dayOfWeek() - 1));
            return DateRange{ mon, mon.addDays(6) };
        }
        case Scope::Month:
            return DateRange{ QDate(t.year(), t.month(), 1),
                              QDate(t.year(), t.month(), t.daysInMonth()) };
        case Scope::Year:
            return DateRange{ QDate(t.year(), 1, 1),
                              QDate(t.year(), 12, 31) };
        case Scope::Someday:
            return std::nullopt;
    }
    return std::nullopt;
}

bool DateHelper::isLate(const std::string& due_date) {
    if (due_date.empty()) return false;
    QDate d = QDate::fromString(QString::fromStdString(due_date), Qt::ISODate);
    return d.isValid() && d < QDate::currentDate();
}

QString DateHelper::scopeLabel(Scope scope) {
    switch (scope) {
        case Scope::Today:   return "Today";
        case Scope::Week:    return "This Week";
        case Scope::Month:   return "This Month";
        case Scope::Year:    return "This Year";
        case Scope::Someday: return "Someday";
    }
    return {};
}

std::string DateHelper::today() {
    return QDate::currentDate().toString(Qt::ISODate).toStdString();
}

std::string DateHelper::now() {
    return QDateTime::currentDateTime()
               .toString(Qt::ISODateWithMs)
               .toStdString();
}
