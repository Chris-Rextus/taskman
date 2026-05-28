// src/core/DateHelper.h

#pragma once

#include "model/Task.h"

#include <optional>
#include <string>
#include <QDate>
#include <QString>


struct DateRange {
    QDate from;
    QDate to;
};

class DateHelper {

    public:
        static std::optional<DateRange> rangeForScope(Scope scope);
        static bool        isLate(const std::string& due_date);
        static QString     scopeLabel(Scope scope);
        static std::string today();
        static std::string now();
};

