// src/model/Task.h

#pragma once
#include <string>

enum class Scope { Today, Week, Month, Year, Someday };
enum class Status { Pending, Done, Late };

struct Task {
    int         id          = 0;
    std::string title;
    std::string description;
    Scope       scope       = Scope::Today;
    std::string due_date;
    Status      status      = Status::Pending;
    std::string created_at;
    std::string updated_at;
};