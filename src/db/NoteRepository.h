// src/db/NoteRepository.h

#pragma once
#include "model/Note.h"
#include <vector>

class NoteRepository {
public:
    std::vector<Note> getAll();
    bool create(Note& note);
    bool update(const Note& note);
    bool remove(int id);
};