// src/ui/StatsView.h

#pragma once
#include "db/TaskRepository.h"
#include <QWidget>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>

class StatsView : public QWidget {
    Q_OBJECT

public:
    explicit StatsView(TaskRepository& repo, QWidget* parent = nullptr);
    void refresh();

private slots:
    void setFilter(const QString& filter);
    void showPeriodDetail(const PeriodRecord& period);
    void showList();

private:
    void buildFilterBar();
    void buildListPage();
    void buildDetailPage();
    void populateList();
    void populateDetail(const PeriodRecord& period);
    void clearList();
    void addPeriodCard(const PeriodRecord& r, int pos);

    TaskRepository& m_repo;
    QString         m_filter = "month";

    QStackedWidget* m_stack          = nullptr;

    // ── list page ─────────────────────────────────────────────────────────────
    QWidget*        m_listPage       = nullptr;
    QWidget*        m_listContent    = nullptr;
    QVBoxLayout*    m_listLayout     = nullptr;
    QScrollArea*    m_listScroll     = nullptr;
    QPushButton*    m_filterBtns[4]  = {};
    QLabel*         m_summaryLabel   = nullptr;

    // ── detail page ───────────────────────────────────────────────────────────
    QWidget*        m_detailPage     = nullptr;
    QWidget*        m_detailContent  = nullptr;
    QVBoxLayout*    m_detailLayout   = nullptr;
    QScrollArea*    m_detailScroll   = nullptr;
    QLabel*         m_detailHeader   = nullptr;
};