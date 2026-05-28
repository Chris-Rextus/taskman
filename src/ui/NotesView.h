// src/ui/NotesView.h

#pragma once
#include "db/NoteRepository.h"
#include "model/Note.h"

#include <QScrollArea>
#include <QVBoxLayout>
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QStackedWidget>

class NoteCard;

class NotesView : public QWidget {
    Q_OBJECT

public:
    explicit NotesView(NoteRepository& repo, QWidget* parent = nullptr);
    void refresh();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;

private slots:
    void openNewNote();
    void openNote(int id);
    void deleteNote(int id);
    void showList();

private:
    void buildListPage();
    void buildDetailPage();
    void populateList();
    void populateDetail(const Note& note);
    void clearList();

    NoteRepository& m_repo;

    QStackedWidget* m_stack         = nullptr;

    // list page
    QWidget*        m_listPage      = nullptr;
    QWidget*        m_cardContainer = nullptr;
    QVBoxLayout*    m_cardLayout    = nullptr;
    QScrollArea*    m_scrollArea    = nullptr;
    QPushButton*    m_fab           = nullptr;

    // detail page
    QWidget*        m_detailPage    = nullptr;
    QLabel*         m_detailTitle   = nullptr;
    QLabel*         m_detailDate    = nullptr;
    QLabel*         m_detailBody    = nullptr;
    int             m_detailNoteId  = 0;
};