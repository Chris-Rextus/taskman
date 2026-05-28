// src/ui/HistoryView.cpp

#include "HistoryView.h"
#include "core/DateHelper.h"

#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMap>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <algorithm>

// ── construction ──────────────────────────────────────────────────────────────

HistoryView::HistoryView(TaskRepository& repo, QWidget* parent)
    : QWidget(parent)
    , m_repo(repo)
{
    setObjectName("historyView");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    buildFilterBar();
    buildScrollArea();

    root->addWidget(m_scrollArea, 1);
}

void HistoryView::buildFilterBar() {
    auto* bar = new QWidget(this);
    bar->setObjectName("historyFilterBar");
    auto* hl  = new QHBoxLayout(bar);
    hl->setContentsMargins(40, 20, 40, 16);
    hl->setSpacing(8);

    // Title
    auto* title = new QLabel("History", bar);
    title->setObjectName("historyTitle");
    hl->addWidget(title);
    hl->addStretch(1);

    // Filter buttons
    struct { const char* label; const char* key; } filters[] = {
        { "Day",   "day"   },
        { "Week",  "week"  },
        { "Month", "month" },
        { "Year",  "year"  },
    };

    for (int i = 0; i < 4; ++i) {
        auto* btn = new QPushButton(filters[i].label, bar);
        btn->setObjectName("historyFilterBtn");
        btn->setCheckable(true);
        btn->setChecked(i == 0);
        btn->setFixedHeight(30);

        QString key = filters[i].key;
        connect(btn, &QPushButton::clicked, this, [this, key]() {
            setFilter(key);
        });

        m_filterBtns[i] = btn;
        hl->addWidget(btn);
    }

    // Add filter bar to main layout
    static_cast<QVBoxLayout*>(layout())->addWidget(bar);

    // Separator
    auto* sep = new QFrame(this);
    sep->setObjectName("historySep");
    sep->setFrameShape(QFrame::HLine);
    sep->setFixedHeight(1);
    static_cast<QVBoxLayout*>(layout())->addWidget(sep);
}

void HistoryView::buildScrollArea() {
    m_content = new QWidget;
    m_content->setObjectName("historyContent");

    m_contentLayout = new QVBoxLayout(m_content);
    m_contentLayout->setContentsMargins(40, 24, 40, 40);
    m_contentLayout->setSpacing(0);
    m_contentLayout->addStretch(1);

    m_scrollArea = new QScrollArea;
    m_scrollArea->setObjectName("historyScrollArea");
    m_scrollArea->setWidget(m_content);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
}

// ── filter ────────────────────────────────────────────────────────────────────

void HistoryView::setFilter(const QString& filter) {
    m_filter = filter;

    const char* keys[] = { "day", "week", "month", "year" };
    for (int i = 0; i < 4; ++i)
        if (m_filterBtns[i])
            m_filterBtns[i]->setChecked(QString(keys[i]) == filter);

    populate();
}

void HistoryView::refresh() {
    populate();
}

// ── rendering ─────────────────────────────────────────────────────────────────

void HistoryView::clearContent() {
    while (m_contentLayout->count() > 1) {
        QLayoutItem* item = m_contentLayout->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
}

void HistoryView::populate() {
    clearContent();
    auto tasks = m_repo.getAll();
    if (tasks.empty()) {
        auto* empty = new QLabel("No tasks in history yet.", m_content);
        empty->setObjectName("historyEmpty");
        empty->setAlignment(Qt::AlignCenter);
        m_contentLayout->insertWidget(0, empty);
        return;
    }

    if      (m_filter == "day")   renderByDay(tasks);
    else if (m_filter == "week")  renderByWeek(tasks);
    else if (m_filter == "month") renderByMonth(tasks);
    else                          renderByYear(tasks);
}

void HistoryView::addGroupHeader(const QString& label) {
    auto* w  = new QWidget(m_content);
    auto* hl = new QHBoxLayout(w);
    hl->setContentsMargins(0, 20, 0, 8);

    auto* lbl = new QLabel(label, w);
    lbl->setObjectName("historyGroupHeader");
    hl->addWidget(lbl);

    auto* line = new QFrame(w);
    line->setObjectName("historyGroupLine");
    line->setFrameShape(QFrame::HLine);
    hl->addWidget(line, 1);

    int pos = m_contentLayout->count() - 1;
    m_contentLayout->insertWidget(pos, w);
}

void HistoryView::addTaskRow(const Task& task) {
    auto* row = new QWidget(m_content);
    row->setObjectName(task.status == Status::Late ? "historyRowLate" : "historyRow");
    auto* hl  = new QHBoxLayout(row);
    hl->setContentsMargins(0, 0, 0, 0);
    hl->setSpacing(12);

    // status dot
    auto* dot = new QLabel(row);
    dot->setFixedSize(8, 8);
    switch (task.status) {
        case Status::Done:    dot->setObjectName("dot-done");    break;
        case Status::Late:    dot->setObjectName("dot-late");    break;
        case Status::Pending: dot->setObjectName("dot-pending"); break;
    }
    hl->addWidget(dot, 0, Qt::AlignVCenter);

    // title
    auto* title = new QLabel(QString::fromStdString(task.title), row);
    if (task.status == Status::Done)
        title->setObjectName("historyTaskDone");
    else if (task.status == Status::Late)
        title->setObjectName("historyTaskLate");
    else
        title->setObjectName("historyTask");
    title->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    hl->addWidget(title, 1, Qt::AlignVCenter);

    // scope badge
    auto* scope = new QLabel(QString::fromStdString(
        [&]() -> std::string {
            switch (task.scope) {
                case Scope::Today:   return "today";
                case Scope::Week:    return "week";
                case Scope::Month:   return "month";
                case Scope::Year:    return "year";
                case Scope::Someday: return "someday";
            }
            return "";
        }()), row);
    scope->setObjectName("historyScopeBadge");
    hl->addWidget(scope, 0, Qt::AlignVCenter);

    // date
    auto* date = new QLabel(row);
    date->setObjectName("historyDate");
    if (!task.created_at.empty()) {
        QDate d = QDate::fromString(
            QString::fromStdString(task.created_at).left(10), Qt::ISODate);
        date->setText(d.toString("MMM d"));
    }
    hl->addWidget(date, 0, Qt::AlignVCenter);

    // status text
    auto* status = new QLabel(row);
    if (task.status == Status::Done) {
        status->setText("✓  done");
        status->setObjectName("historyStatusDone");
    } else if (task.status == Status::Late) {
        status->setText("✕  failed");
        status->setObjectName("historyStatusLate");
    } else {
        status->setText("·  pending");
        status->setObjectName("historyStatusPending");
    }
    hl->addWidget(status, 0, Qt::AlignVCenter);

    // thin divider
    auto* div = new QFrame(m_content);
    div->setObjectName("historyRowDiv");
    div->setFrameShape(QFrame::HLine);
    div->setFixedHeight(1);
    m_contentLayout->insertWidget(m_contentLayout->count() - 1, div);
}

void HistoryView::renderByDay(const std::vector<Task>& tasks) {
    QMap<QString, std::vector<Task>> groups;
    for (auto& t : tasks) {
        QString day = QString::fromStdString(t.created_at).left(10);
        groups[day].push_back(t);
    }
    // iterate newest first
    auto keys = groups.keys();
    std::sort(keys.begin(), keys.end(), std::greater<QString>());
    for (auto& key : keys) {
        QDate d = QDate::fromString(key, Qt::ISODate);
        QString label = d.toString("dddd, MMMM d yyyy");
        if (d == QDate::currentDate()) label = "Today  ·  " + label;
        addGroupHeader(label);
        for (auto& t : groups[key]) addTaskRow(t);
    }
}

void HistoryView::renderByWeek(const std::vector<Task>& tasks) {
    // key: "YYYY-WW"
    QMap<QString, std::vector<Task>> groups;
    for (auto& t : tasks) {
        QDate d = QDate::fromString(
            QString::fromStdString(t.created_at).left(10), Qt::ISODate);
        QString key = QString("%1-%2")
            .arg(d.year()).arg(d.weekNumber(), 2, 10, QChar('0'));
        groups[key].push_back(t);
    }
    auto keys = groups.keys();
    std::sort(keys.begin(), keys.end(), std::greater<QString>());
    for (auto& key : keys) {
        // reconstruct Monday of that week
        auto& first = groups[key].back();
        QDate d = QDate::fromString(
            QString::fromStdString(first.created_at).left(10), Qt::ISODate);
        QDate mon = d.addDays(-(d.dayOfWeek() - 1));
        QDate sun = mon.addDays(6);
        QString label;
        if (mon.month() == sun.month())
            label = mon.toString("MMMM d") + " – " + sun.toString("d, yyyy");
        else
            label = mon.toString("MMM d") + " – " + sun.toString("MMM d, yyyy");
        addGroupHeader("Week " + QString::number(d.weekNumber()) + "  ·  " + label);
        for (auto& t : groups[key]) addTaskRow(t);
    }
}

void HistoryView::renderByMonth(const std::vector<Task>& tasks) {
    QMap<QString, std::vector<Task>> groups;
    for (auto& t : tasks) {
        QString key = QString::fromStdString(t.created_at).left(7); // "YYYY-MM"
        groups[key].push_back(t);
    }
    auto keys = groups.keys();
    std::sort(keys.begin(), keys.end(), std::greater<QString>());
    for (auto& key : keys) {
        QDate d = QDate::fromString(key + "-01", Qt::ISODate);
        addGroupHeader(d.toString("MMMM yyyy"));
        for (auto& t : groups[key]) addTaskRow(t);
    }
}

void HistoryView::renderByYear(const std::vector<Task>& tasks) {
    QMap<QString, std::vector<Task>> groups;
    for (auto& t : tasks) {
        QString key = QString::fromStdString(t.created_at).left(4);
        groups[key].push_back(t);
    }
    auto keys = groups.keys();
    std::sort(keys.begin(), keys.end(), std::greater<QString>());
    for (auto& key : keys) {
        addGroupHeader(key);
        for (auto& t : groups[key]) addTaskRow(t);
    }
}   