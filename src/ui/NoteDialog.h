// src/ui/NoteDialog.h

#pragma once
#include "model/Note.h"
#include <QDialog>

class QLineEdit;
class QTextEdit;
class QPushButton;

class NoteDialog : public QDialog {
    Q_OBJECT

public:
    explicit NoteDialog(QWidget* parent = nullptr);
    void populate(const Note& note);
    bool isEditMode() const { return m_editMode; }

signals:
    void noteCreated(Note note);
    void noteUpdated(Note note);

private slots:
    void onAccepted();

private:
    bool        m_editMode = false;
    int         m_editId   = 0;

    QLineEdit*  m_titleEdit = nullptr;
    QTextEdit*  m_bodyEdit  = nullptr;
    QPushButton* m_okBtn    = nullptr;
};