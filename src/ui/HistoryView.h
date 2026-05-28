// src/ui/HistoryView.h

#pragma once
#include "db/TaskRepository.h"
#include "model/Task.h"

#include <QWidget>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QLabel>
#include <QPushButton>
#include <QDate>

class HistoryView : public QWidget {
    Q_OBJECT

public:
    explicit HistoryView(TaskRepository& repo, QWidget* parent = nullptr);
    void refresh();

private slots:
    void setFilter(const QString& filter);

private:
    void buildFilterBar();
    void buildScrollArea();
    void populate();

    // Groups tasks by date bucket and renders them
    void renderByDay   (const std::vector<Task>& tasks);
    void renderByWeek  (const std::vector<Task>& tasks);
    void renderByMonth (const std::vector<Task>& tasks);
    void renderByYear  (const std::vector<Task>& tasks);

    void addGroupHeader(const QString& label);
    void addTaskRow    (const Task& task);
    void clearContent  ();

    TaskRepository& m_repo;
    QString         m_filter = "day"; // "day" | "week" | "month" | "year"

    QScrollArea*  m_scrollArea    = nullptr;
    QWidget*      m_content       = nullptr;
    QVBoxLayout*  m_contentLayout = nullptr;

    QPushButton*  m_filterBtns[4] = {};
};