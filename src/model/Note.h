// src/model/Note.h

#pragma once
#include <string>

struct Note {
    int         id         = 0;
    std::string title;
    std::string body;
    std::string created_at;
    std::string updated_at;
};