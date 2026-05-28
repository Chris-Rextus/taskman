// src/ui/StatsView.cpp

#include "StatsView.h"

#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QVBoxLayout>

// ── construction ──────────────────────────────────────────────────────────────

StatsView::StatsView(TaskRepository& repo, QWidget* parent)
    : QWidget(parent), m_repo(repo)
{
    setObjectName("statsView");

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_stack = new QStackedWidget(this);
    root->addWidget(m_stack);

    buildListPage();
    buildDetailPage();

    m_stack->addWidget(m_listPage);
    m_stack->addWidget(m_detailPage);
    m_stack->setCurrentIndex(0);
}

void StatsView::buildListPage() {
    m_listPage = new QWidget;
    m_listPage->setObjectName("statsView");
    auto* root = new QVBoxLayout(m_listPage);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ── filter bar ────────────────────────────────────────────────────────────
    auto* bar = new QWidget(m_listPage);
    bar->setObjectName("historyFilterBar");
    auto* hl  = new QHBoxLayout(bar);
    hl->setContentsMargins(40, 20, 40, 16);
    hl->setSpacing(8);

    auto* title = new QLabel("Statistics", bar);
    title->setObjectName("historyTitle");
    hl->addWidget(title);
    hl->addStretch(1);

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
        btn->setChecked(QString(filters[i].key) == m_filter);
        btn->setFixedHeight(30);
        QString key = filters[i].key;
        connect(btn, &QPushButton::clicked, this, [this, key]() { setFilter(key); });
        m_filterBtns[i] = btn;
        hl->addWidget(btn);
    }
    root->addWidget(bar);

    auto* sep = new QFrame(m_listPage);
    sep->setObjectName("historySep");
    sep->setFrameShape(QFrame::HLine);
    sep->setFixedHeight(1);
    root->addWidget(sep);

    // ── summary strip ─────────────────────────────────────────────────────────
    m_summaryLabel = new QLabel(m_listPage);
    m_summaryLabel->setObjectName("statsSummaryStrip");
    m_summaryLabel->setContentsMargins(40, 12, 40, 12);
    root->addWidget(m_summaryLabel);

    // ── scroll list ───────────────────────────────────────────────────────────
    m_listContent = new QWidget;
    m_listContent->setObjectName("statsContent");
    m_listLayout  = new QVBoxLayout(m_listContent);
    m_listLayout->setContentsMargins(40, 16, 40, 40);
    m_listLayout->setSpacing(8);
    m_listLayout->addStretch(1);

    m_listScroll = new QScrollArea;
    m_listScroll->setObjectName("historyScrollArea");
    m_listScroll->setWidget(m_listContent);
    m_listScroll->setWidgetResizable(true);
    m_listScroll->setFrameShape(QFrame::NoFrame);
    m_listScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    root->addWidget(m_listScroll, 1);
}

void StatsView::buildDetailPage() {
    m_detailPage = new QWidget;
    m_detailPage->setObjectName("statsView");
    auto* root = new QVBoxLayout(m_detailPage);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ── header bar ────────────────────────────────────────────────────────────
    auto* bar = new QWidget(m_detailPage);
    bar->setObjectName("historyFilterBar");
    auto* hl  = new QHBoxLayout(bar);
    hl->setContentsMargins(40, 20, 40, 16);
    hl->setSpacing(12);

    auto* backBtn = new QPushButton("← Back", bar);
    backBtn->setObjectName("statsBackBtn");
    backBtn->setFixedHeight(30);
    connect(backBtn, &QPushButton::clicked, this, &StatsView::showList);
    hl->addWidget(backBtn);

    m_detailHeader = new QLabel(bar);
    m_detailHeader->setObjectName("historyTitle");
    hl->addWidget(m_detailHeader, 1);

    root->addWidget(bar);

    auto* sep = new QFrame(m_detailPage);
    sep->setObjectName("historySep");
    sep->setFrameShape(QFrame::HLine);
    sep->setFixedHeight(1);
    root->addWidget(sep);

    // ── scroll detail ─────────────────────────────────────────────────────────
    m_detailContent = new QWidget;
    m_detailContent->setObjectName("statsContent");
    m_detailLayout  = new QVBoxLayout(m_detailContent);
    m_detailLayout->setContentsMargins(40, 24, 40, 40);
    m_detailLayout->setSpacing(6);
    m_detailLayout->addStretch(1);

    m_detailScroll = new QScrollArea;
    m_detailScroll->setObjectName("historyScrollArea");
    m_detailScroll->setWidget(m_detailContent);
    m_detailScroll->setWidgetResizable(true);
    m_detailScroll->setFrameShape(QFrame::NoFrame);
    m_detailScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    root->addWidget(m_detailScroll, 1);
}

// ── filter & refresh ──────────────────────────────────────────────────────────

void StatsView::setFilter(const QString& filter) {
    m_filter = filter;
    const char* keys[] = { "day", "week", "month", "year" };
    for (int i = 0; i < 4; ++i)
        if (m_filterBtns[i])
            m_filterBtns[i]->setChecked(QString(keys[i]) == filter);
    showList();
    populateList();
}

void StatsView::refresh() {
    for (auto& type : {"day", "week", "month", "year"})
        m_repo.rebuildPeriods(type);
    populateList();
}

void StatsView::showList() {
    m_stack->setCurrentIndex(0);
    populateList();
}

// ── list page ─────────────────────────────────────────────────────────────────

void StatsView::clearList() {
    while (m_listLayout->count() > 1) {
        QLayoutItem* item = m_listLayout->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
}

void StatsView::populateList() {
    clearList();
    auto periods = m_repo.getPeriods(m_filter);

    if (periods.empty()) {
        auto* empty = new QLabel("No data yet.", m_listContent);
        empty->setObjectName("historyEmpty");
        empty->setAlignment(Qt::AlignCenter);
        m_listLayout->insertWidget(0, empty);
        m_summaryLabel->setText("");
        return;
    }

    // overall summary
    int totalAll = 0, doneAll = 0, lateAll = 0, pendingAll = 0;
    for (auto& p : periods) {
        totalAll   += p.total;
        doneAll    += p.done;
        lateAll    += p.late;
        pendingAll += p.pending;
    }
    double rate = totalAll > 0 ? (double)doneAll / totalAll * 100.0 : 0.0;
    m_summaryLabel->setText(
        QString("  %1 periods  ·  %2 tasks total  ·  %3 done  ·  %4 failed  ·  "
                "<b>%5% overall</b>")
            .arg(periods.size())
            .arg(totalAll)
            .arg(doneAll)
            .arg(lateAll)
            .arg(QString::asprintf("%.0f", rate))
    );

    int pos = 0;
    for (auto& p : periods)
        addPeriodCard(p, pos++);
}

void StatsView::addPeriodCard(const PeriodRecord& r, int pos) {
    auto* card = new QWidget(m_listContent);
    card->setObjectName("statsCard");
    card->setCursor(Qt::PointingHandCursor);

    auto* root = new QVBoxLayout(card);
    root->setContentsMargins(20, 14, 20, 14);
    root->setSpacing(8);

    // ── top row: label + rate ─────────────────────────────────────────────────
    auto* topRow = new QHBoxLayout;
    topRow->setContentsMargins(0, 0, 0, 0);

    auto* lbl = new QLabel(r.label, card);
    lbl->setObjectName("statsCardLabel");
    lbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    topRow->addWidget(lbl, 1);

    QString rateStr = QString::asprintf("%.0f%%", r.rate());
    auto* rateLbl = new QLabel(rateStr, card);
    rateLbl->setObjectName(
        r.rate() >= 80 ? "statsRateGood" :
        r.rate() >= 40 ? "statsRateMid"  : "statsRateBad");
    rateLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    topRow->addWidget(rateLbl, 0, Qt::AlignVCenter);

    root->addLayout(topRow);

    // ── progress bar ──────────────────────────────────────────────────────────
    auto* barWidget = new QProgressBar(card);
    barWidget->setObjectName("statsProgressBar");
    barWidget->setMinimum(0);
    barWidget->setMaximum(r.total > 0 ? r.total : 1);
    barWidget->setValue(r.done);
    barWidget->setFixedHeight(6);
    barWidget->setTextVisible(false);
    barWidget->setAttribute(Qt::WA_TransparentForMouseEvents);
    barWidget->setProperty("rate",
        r.rate() >= 80 ? "good" : r.rate() >= 40 ? "mid" : "bad");
    root->addWidget(barWidget);

    // ── pill row ──────────────────────────────────────────────────────────────
    auto* pillRow = new QHBoxLayout;
    pillRow->setContentsMargins(0, 0, 0, 0);
    pillRow->setSpacing(6);

    auto addPill = [&](const QString& text, const QString& obj) {
        auto* p = new QLabel(text, card);
        p->setObjectName(obj);
        p->setAttribute(Qt::WA_TransparentForMouseEvents);
        pillRow->addWidget(p);
    };

    addPill(QString("%1 tasks").arg(r.total),   "statsPillTotal");
    addPill(QString("%1 done").arg(r.done),     "statsPillDone");
    addPill(QString("%1 failed").arg(r.late),   "statsPillLate");
    addPill(QString("%1 pending").arg(r.pending), "statsPillPending");

    // date range on the right
    pillRow->addStretch(1);
    QString range = r.date_from == r.date_to
        ? r.date_from
        : r.date_from + " → " + r.date_to;
    auto* dateLbl = new QLabel(range, card);
    dateLbl->setObjectName("historyDate");
    dateLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    pillRow->addWidget(dateLbl);

    root->addLayout(pillRow);

    // click to open detail
    PeriodRecord captured = r;
    card->installEventFilter(this);
    connect(card, &QWidget::destroyed, [](){});  // keep alive

    // use a transparent overlay button for click detection
    auto* clickOverlay = new QPushButton(card);
    clickOverlay->setObjectName("statsCardOverlay");
    clickOverlay->setGeometry(0, 0, 2000, 200);
    clickOverlay->lower();
    clickOverlay->setAttribute(Qt::WA_TransparentForMouseEvents, false);
    connect(clickOverlay, &QPushButton::clicked, this, [this, captured]() {
        showPeriodDetail(captured);
    });

    m_listLayout->insertWidget(pos, card);
}

// ── detail page ───────────────────────────────────────────────────────────────

void StatsView::showPeriodDetail(const PeriodRecord& period) {
    m_stack->setCurrentIndex(1);
    populateDetail(period);
}

void StatsView::populateDetail(const PeriodRecord& period) {
    // clear existing detail content
    while (m_detailLayout->count() > 1) {
        QLayoutItem* item = m_detailLayout->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    m_detailHeader->setText(period.label);

    // ── stats summary card ────────────────────────────────────────────────────
    auto* summary = new QWidget(m_detailContent);
    summary->setObjectName("statsSummaryCard");
    auto* sl = new QHBoxLayout(summary);
    sl->setContentsMargins(24, 18, 24, 18);
    sl->setSpacing(32);

    auto addStat = [&](const QString& val, const QString& lbl) {
        auto* col = new QWidget(summary);
        auto* cl  = new QVBoxLayout(col);
        cl->setContentsMargins(0, 0, 0, 0);
        cl->setSpacing(2);
        auto* v = new QLabel(val, col);
        v->setObjectName("statsSummaryValue");
        auto* l = new QLabel(lbl, col);
        l->setObjectName("statsSummaryLabel");
        cl->addWidget(v);
        cl->addWidget(l);
        sl->addWidget(col);
    };

    addStat(QString::number(period.total),              "Total");
    addStat(QString::number(period.done),               "Done");
    addStat(QString::number(period.late),               "Failed");
    addStat(QString::number(period.pending),            "Pending");
    addStat(QString::asprintf("%.0f%%", period.rate()), "Completion");
    sl->addStretch(1);

    m_detailLayout->insertWidget(0, summary);

    // ── task list ─────────────────────────────────────────────────────────────
    auto* tasksHeader = new QLabel("Tasks in this period", m_detailContent);
    tasksHeader->setObjectName("statsDetailSectionLabel");
    m_detailLayout->insertWidget(1, tasksHeader);

    auto tasks = m_repo.getTasksForPeriod(period);

    if (tasks.empty()) {
        auto* empty = new QLabel("No tasks found for this period.", m_detailContent);
        empty->setObjectName("historyEmpty");
        m_detailLayout->insertWidget(2, empty);
        return;
    }

    int pos = 2;
    for (auto& t : tasks) {
        auto* row = new QWidget(m_detailContent);
        row->setObjectName(
            t.status == Status::Late ? "historyRowLate" : "historyRow");

        auto* hl = new QHBoxLayout(row);
        hl->setContentsMargins(16, 0, 16, 0);
        hl->setSpacing(12);

        // dot
        auto* dot = new QLabel(row);
        dot->setFixedSize(8, 8);
        dot->setObjectName(
            t.status == Status::Done    ? "dot-done" :
            t.status == Status::Late    ? "dot-late" : "dot-pending");
        hl->addWidget(dot, 0, Qt::AlignVCenter);

        // title
        auto* title = new QLabel(QString::fromStdString(t.title), row);
        title->setObjectName(
            t.status == Status::Done ? "historyTaskDone" :
            t.status == Status::Late ? "historyTaskLate" : "historyTask");
        title->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        hl->addWidget(title, 1, Qt::AlignVCenter);

        // scope badge
        auto addBadge = [&](const QString& text, const QString& obj) {
            auto* b = new QLabel(text, row);
            b->setObjectName(obj);
            hl->addWidget(b, 0, Qt::AlignVCenter);
        };

        QString scopeStr;
        switch (t.scope) {
            case Scope::Today:   scopeStr = "today";   break;
            case Scope::Week:    scopeStr = "week";    break;
            case Scope::Month:   scopeStr = "month";   break;
            case Scope::Year:    scopeStr = "year";    break;
            case Scope::Someday: scopeStr = "someday"; break;
        }
        addBadge(scopeStr, "historyScopeBadge");

        // due date
        if (!t.due_date.empty()) {
            QDate d = QDate::fromString(
                QString::fromStdString(t.due_date), Qt::ISODate);
            auto* dateLbl = new QLabel(d.toString("MMM d"), row);
            dateLbl->setObjectName("historyDate");
            hl->addWidget(dateLbl, 0, Qt::AlignVCenter);
        }

        // status
        auto* status = new QLabel(
            t.status == Status::Done ? "✓  done" :
            t.status == Status::Late ? "✕  failed" : "·  pending", row);
        status->setObjectName(
            t.status == Status::Done ? "historyStatusDone" :
            t.status == Status::Late ? "historyStatusLate" : "historyStatusPending");
        hl->addWidget(status, 0, Qt::AlignVCenter);

        m_detailLayout->insertWidget(pos++, row);

        // divider
        auto* div = new QFrame(m_detailContent);
        div->setObjectName("historyRowDiv");
        div->setFrameShape(QFrame::HLine);
        div->setFixedHeight(1);
        m_detailLayout->insertWidget(pos++, div);
    }
}