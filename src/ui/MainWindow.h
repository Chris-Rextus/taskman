// src/ui/MainWindow.h

#pragma once
#include "model/Task.h"
#include "db/TaskRepository.h"
#include "db/NoteRepository.h"

#include <QMainWindow>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QStackedWidget>

class HistoryView;
class StatsView;
class NotesView;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void loadScope(Scope scope);
    void showHistory();
    void showStats();
    void openNewTaskDialog();
    void openEditDialog(int taskId);
    void onTitleChanged(int id, const QString& newTitle);
    void onScopeChangeRequested(int id, Scope newScope);
    void onMidnightTick();
    void openSettings();
    void showNotes();

private:
    void buildSidebar();
    void buildCentralArea();
    void buildFab();
    void buildMidnightTimer();
    void setScopeButtonActive(Scope scope);
    void positionFab();

    Scope            m_activeScope   = Scope::Today;
    bool             m_historyActive = false;
    TaskRepository   m_repo;

    QPushButton*     m_scopeButtons[5] = {};
    QPushButton*     m_historyBtn      = nullptr;
    QPushButton*     m_statsBtn        = nullptr;
    QPushButton*     m_settingsBtn     = nullptr;

    QStackedWidget*  m_stack         = nullptr;

    QScrollArea*     m_scrollArea    = nullptr;
    QWidget*         m_cardContainer = nullptr;
    QVBoxLayout*     m_cardLayout    = nullptr;
    QLabel*          m_scopeHeader   = nullptr;

    HistoryView*     m_historyView   = nullptr;
    StatsView*       m_statsView     = nullptr;

    QPushButton*     m_fab           = nullptr;
    QTimer*          m_midnightTimer = nullptr;

    NoteRepository   m_noteRepo;
    NotesView*       m_notesView  = nullptr;
    QPushButton*     m_notesBtn   = nullptr;
};