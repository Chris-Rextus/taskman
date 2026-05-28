// stc/db/Database.h

#pragma once
#include <QString>

class Database {
    public:
        static bool init();

    private:
        static QString resolvePath();
};