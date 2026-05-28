// src/ui/MainWindow.cpp

#include "MainWindow.h"
#include "TaskCard.h"
#include "NewTaskDialog.h"
#include "core/DateHelper.h"
#include "HistoryView.h"
#include "SettingsDialog.h"
#include "StatsView.h"
#include "NotesView.h"

#include <QDate>
#include <QDateTime>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMessageBox>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

// ── construction ──────────────────────────────────────────────────────────────

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setObjectName("MainWindow");
    setWindowTitle("taskman");
    setMinimumSize(720, 500);
    resize(960, 660);

    auto* central = new QWidget(this);
    central->setObjectName("centralRoot");
    setCentralWidget(central);

    auto* rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto* sidebar = new QFrame(central);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(190);
    sidebar->setFrameShape(QFrame::NoFrame);
    buildSidebar();
    rootLayout->addWidget(sidebar);

    auto* sep = new QFrame(central);
    sep->setObjectName("sidebarSep");
    sep->setFrameShape(QFrame::VLine);
    sep->setFixedWidth(1);
    rootLayout->addWidget(sep);

    buildCentralArea();
    rootLayout->addWidget(m_stack, 1);

    buildFab();
    m_repo.flushLateStatuses();
    loadScope(Scope::Today);
    buildMidnightTimer();
}

// ── sidebar ───────────────────────────────────────────────────────────────────

void MainWindow::buildSidebar() {
    auto* sidebar = findChild<QFrame*>("sidebar");
    auto* vl      = new QVBoxLayout(sidebar);
    vl->setContentsMargins(0, 0, 0, 0);
    vl->setSpacing(0);

    auto* header = new QLabel("taskman", sidebar);
    header->setObjectName("appHeader");
    header->setAlignment(Qt::AlignCenter);
    header->setFixedHeight(56);
    vl->addWidget(header);

    auto* rule = new QFrame(sidebar);
    rule->setObjectName("headerRule");
    rule->setFrameShape(QFrame::HLine);
    rule->setFixedHeight(1);
    vl->addWidget(rule);

    vl->addSpacing(8);

    struct { const char* label; const char* key; Scope scope; } items[] = {
        { "Today",      "1", Scope::Today   },
        { "This Week",  "2", Scope::Week    },
        { "This Month", "3", Scope::Month   },
        { "This Year",  "4", Scope::Year    },
        { "Someday",    "5", Scope::Someday },
    };

    for (auto& item : items) {
        auto* btn = new QPushButton(sidebar);
        btn->setObjectName("scopeBtn");
        btn->setCheckable(true);
        btn->setFlat(true);
        btn->setFixedHeight(44);

        auto* w  = new QWidget(btn);
        w->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto* hl = new QHBoxLayout(w);
        hl->setContentsMargins(18, 0, 14, 0);

        auto* lbl  = new QLabel(item.label, w);
        lbl->setObjectName("scopeBtnLabel");
        lbl->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto* hint = new QLabel(item.key, w);
        hint->setObjectName("scopeBtnHint");
        hint->setAttribute(Qt::WA_TransparentForMouseEvents);

        hl->addWidget(lbl, 1);
        hl->addWidget(hint, 0);

        auto* btnLayout = new QHBoxLayout(btn);
        btnLayout->setContentsMargins(0, 0, 0, 0);
        btnLayout->addWidget(w);

        m_scopeButtons[static_cast<int>(item.scope)] = btn;

        Scope s = item.scope;
        connect(btn, &QPushButton::clicked, this, [this, s]() { loadScope(s); });
        vl->addWidget(btn);
    }

    // ── settings button ───────────────────────────────────────────────────────
    auto* settingsSep = new QFrame(sidebar);
    settingsSep->setObjectName("headerRule");
    settingsSep->setFrameShape(QFrame::HLine);
    settingsSep->setFixedHeight(1);
    vl->addWidget(settingsSep);

    m_settingsBtn = new QPushButton(sidebar);
    m_settingsBtn->setObjectName("settingsBtn");
    m_settingsBtn->setFlat(true);
    m_settingsBtn->setFixedHeight(44);

    auto* sw  = new QWidget(m_settingsBtn);
    sw->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* shl = new QHBoxLayout(sw);
    shl->setContentsMargins(18, 0, 14, 0);
    auto* slbl  = new QLabel("Settings", sw);
    slbl->setObjectName("scopeBtnLabel");
    slbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* sicon = new QLabel("⚙", sw);
    sicon->setObjectName("scopeBtnHint");
    sicon->setAttribute(Qt::WA_TransparentForMouseEvents);
    shl->addWidget(slbl, 1);
    shl->addWidget(sicon, 0);
    auto* sbl = new QHBoxLayout(m_settingsBtn);
    sbl->setContentsMargins(0, 0, 0, 0);
    sbl->addWidget(sw);
    connect(m_settingsBtn, &QPushButton::clicked, this, &MainWindow::openSettings);
    vl->addWidget(m_settingsBtn);

    vl->addStretch(1);

    // ── history button ────────────────────────────────────────────────────────
    m_historyBtn = new QPushButton(sidebar);
    m_historyBtn->setObjectName("historyBtn");
    m_historyBtn->setCheckable(true);
    m_historyBtn->setFlat(true);
    m_historyBtn->setFixedHeight(44);

    auto* hw  = new QWidget(m_historyBtn);
    hw->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* hhl = new QHBoxLayout(hw);
    hhl->setContentsMargins(18, 0, 14, 0);
    auto* hlbl  = new QLabel("History", hw);
    hlbl->setObjectName("scopeBtnLabel");
    hlbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* hhint = new QLabel("H", hw);
    hhint->setObjectName("scopeBtnHint");
    hhint->setAttribute(Qt::WA_TransparentForMouseEvents);
    hhl->addWidget(hlbl, 1);
    hhl->addWidget(hhint, 0);
    auto* hbl = new QHBoxLayout(m_historyBtn);
    hbl->setContentsMargins(0, 0, 0, 0);
    hbl->addWidget(hw);
    connect(m_historyBtn, &QPushButton::clicked, this, &MainWindow::showHistory);
    vl->addWidget(m_historyBtn);

    // ── stats button ──────────────────────────────────────────────────────────
    m_statsBtn = new QPushButton(sidebar);
    m_statsBtn->setObjectName("historyBtn");
    m_statsBtn->setCheckable(true);
    m_statsBtn->setFlat(true);
    m_statsBtn->setFixedHeight(44);

    auto* stw  = new QWidget(m_statsBtn);
    stw->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* sthl = new QHBoxLayout(stw);
    sthl->setContentsMargins(18, 0, 14, 0);
    auto* stlbl  = new QLabel("Statistics", stw);
    stlbl->setObjectName("scopeBtnLabel");
    stlbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* sthint = new QLabel("S", stw);
    sthint->setObjectName("scopeBtnHint");
    sthint->setAttribute(Qt::WA_TransparentForMouseEvents);
    sthl->addWidget(stlbl, 1);
    sthl->addWidget(sthint, 0);
    auto* stbl = new QHBoxLayout(m_statsBtn);
    stbl->setContentsMargins(0, 0, 0, 0);
    stbl->addWidget(stw);
    connect(m_statsBtn, &QPushButton::clicked, this, &MainWindow::showStats);
    vl->addWidget(m_statsBtn);
    auto* hint = new QLabel("Ctrl+N  new task\nCtrl+Q  quit", sidebar);
    hint->setObjectName("sidebarHint");
    hint->setAlignment(Qt::AlignCenter);
    vl->addWidget(hint);
    vl->addSpacing(16);

    // notes button
    m_notesBtn = new QPushButton(sidebar);
    m_notesBtn->setObjectName("historyBtn");
    m_notesBtn->setCheckable(true);
    m_notesBtn->setFlat(true);
    m_notesBtn->setFixedHeight(44);
    auto* nw  = new QWidget(m_notesBtn);
    nw->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* nhl = new QHBoxLayout(nw);
    nhl->setContentsMargins(18, 0, 14, 0);
    auto* nlbl  = new QLabel("Notes", nw);
    nlbl->setObjectName("scopeBtnLabel");
    nlbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* nhint = new QLabel("N", nw);
    nhint->setObjectName("scopeBtnHint");
    nhint->setAttribute(Qt::WA_TransparentForMouseEvents);
    nhl->addWidget(nlbl, 1);
    nhl->addWidget(nhint, 0);
    auto* nbl = new QHBoxLayout(m_notesBtn);
    nbl->setContentsMargins(0, 0, 0, 0);
    nbl->addWidget(nw);
    connect(m_notesBtn, &QPushButton::clicked, this, &MainWindow::showNotes);
    vl->addWidget(m_notesBtn);
}

// ── central area ──────────────────────────────────────────────────────────────

void MainWindow::buildCentralArea() {
    m_stack = new QStackedWidget;
    m_stack->setObjectName("mainStack");

    // page 0: scope view
    auto* scopePage = new QWidget;
    scopePage->setObjectName("scopePage");

    m_cardContainer = new QWidget(scopePage);
    m_cardContainer->setObjectName("cardContainer");

    m_cardLayout = new QVBoxLayout(m_cardContainer);
    m_cardLayout->setContentsMargins(40, 32, 40, 88);
    m_cardLayout->setSpacing(8);

    m_scopeHeader = new QLabel(m_cardContainer);
    m_scopeHeader->setObjectName("scopeHeader");
    m_cardLayout->addWidget(m_scopeHeader);
    m_cardLayout->addSpacing(12);
    m_cardLayout->addStretch(1);

    m_scrollArea = new QScrollArea(scopePage);
    m_scrollArea->setObjectName("mainScrollArea");
    m_scrollArea->setWidget(m_cardContainer);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto* scopeLayout = new QVBoxLayout(scopePage);
    scopeLayout->setContentsMargins(0, 0, 0, 0);
    scopeLayout->addWidget(m_scrollArea);

    // page 1: history
    m_historyView = new HistoryView(m_repo);

    // page 2: stats
    m_statsView = new StatsView(m_repo);

    m_stack->addWidget(scopePage);
    m_stack->addWidget(m_historyView);
    m_stack->addWidget(m_statsView);

    m_notesView = new NotesView(m_noteRepo);
    m_stack->addWidget(m_notesView);

    m_stack->setCurrentIndex(0);
}

// ── FAB ───────────────────────────────────────────────────────────────────────

void MainWindow::buildFab() {
    auto* central = findChild<QWidget*>("centralRoot");
    m_fab = new QPushButton("+", central);
    m_fab->setObjectName("fab");
    m_fab->setFixedSize(52, 52);
    m_fab->setCursor(Qt::PointingHandCursor);
    connect(m_fab, &QPushButton::clicked, this, &MainWindow::openNewTaskDialog);
    m_fab->raise();
    positionFab();
}

void MainWindow::positionFab() {
    if (!m_fab) return;
    auto* central = findChild<QWidget*>("centralRoot");
    if (!central) return;
    m_fab->move(central->width()  - m_fab->width()  - 28,
                central->height() - m_fab->height() - 28);
}

// ── loading ───────────────────────────────────────────────────────────────────

void MainWindow::loadScope(Scope scope) {
    m_historyActive = false;
    m_stack->setCurrentIndex(0);
    if (m_fab) m_fab->show();
    if (m_historyBtn) m_historyBtn->setChecked(false);
    if (m_statsBtn)   m_statsBtn->setChecked(false);
    m_activeScope = scope;
    setScopeButtonActive(scope);

    while (m_cardLayout->count() > 3) {
        QLayoutItem* item = m_cardLayout->takeAt(2);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }

    std::vector<Task> tasks = m_repo.getByScope(scope);

    std::vector<Task> pending, done;
    for (auto& t : tasks)
        (t.status == Status::Done ? done : pending).push_back(t);

    int insertPos = 2;
    auto addCard = [&](const Task& t) {
        auto* card = new TaskCard(t, m_cardContainer);
        m_cardLayout->insertWidget(insertPos++, card);

        connect(card, &TaskCard::doneToggled, this, [this, scope](int id) {
            m_repo.markDone(id);
            loadScope(scope);
        });
        connect(card, &TaskCard::titleChanged,
                this, &MainWindow::onTitleChanged);
        connect(card, &TaskCard::deleteRequested, this, [this, scope](int id) {
            m_repo.remove(id);
            loadScope(scope);
        });
        connect(card, &TaskCard::scopeChangeRequested,
                this, &MainWindow::onScopeChangeRequested);
        connect(card, &TaskCard::editRequested,
                this, &MainWindow::openEditDialog);
    };

    for (auto& t : pending) addCard(t);
    for (auto& t : done)    addCard(t);

    QDate today = QDate::currentDate();
    QString scopeName = DateHelper::scopeLabel(scope);
    QString dateLine;

    switch (scope) {
        case Scope::Today:
            dateLine = today.toString("dddd, MMMM d yyyy");
            break;
        case Scope::Week: {
            QDate mon = today.addDays(-(today.dayOfWeek() - 1));
            QDate sun = mon.addDays(6);
            if (mon.month() == sun.month())
                dateLine = mon.toString("MMMM d") + " – " + sun.toString("d, yyyy");
            else if (mon.year() == sun.year())
                dateLine = mon.toString("MMM d") + " – " + sun.toString("MMM d, yyyy");
            else
                dateLine = mon.toString("MMM d yyyy") + " – " + sun.toString("MMM d yyyy");
            break;
        }
        case Scope::Month:
            dateLine = today.toString("MMMM yyyy") + "  ·  "
                     + QString::number(today.daysInMonth()) + " days";
            break;
        case Scope::Year:
            dateLine = QString::number(today.year()) + "  ·  Jan 1 – Dec 31";
            break;
        case Scope::Someday:
            dateLine = "No deadline";
            break;
    }

    if (m_scopeHeader) {
        m_scopeHeader->setText(
            "<span style='font-size:20px;font-weight:700;color:#1a1a2e;'>"
            + scopeName +
            "</span>"
            "&nbsp;&nbsp;&nbsp;"
            "<span style='font-size:12px;font-weight:400;color:#9090a8;'>"
            + dateLine +
            "</span>"
        );
    }
    if (m_notesBtn) m_notesBtn->setChecked(false);

    setWindowTitle("taskman — " + scopeName);
}

void MainWindow::setScopeButtonActive(Scope scope) {
    for (int i = 0; i < 5; ++i)
        if (m_scopeButtons[i])
            m_scopeButtons[i]->setChecked(i == static_cast<int>(scope));
}

// ── dialogs ───────────────────────────────────────────────────────────────────

void MainWindow::openNewTaskDialog() {
    auto* dlg = new NewTaskDialog(m_activeScope, this);
    connect(dlg, &NewTaskDialog::taskCreated, this, [this](Task t) {
        m_repo.create(t);
        loadScope(m_activeScope);
    });
    dlg->exec();
    dlg->deleteLater();
}

void MainWindow::openEditDialog(int taskId) {
    auto tasks = m_repo.getByScope(m_activeScope);
    Task* found = nullptr;
    for (auto& t : tasks)
        if (t.id == taskId) { found = &t; break; }
    if (!found) return;

    auto* dlg = new NewTaskDialog(m_activeScope, this);
    dlg->populate(*found);
    connect(dlg, &NewTaskDialog::taskUpdated, this, [this](Task t) {
        t.updated_at = DateHelper::now();
        m_repo.update(t);
        loadScope(m_activeScope);
    });
    dlg->exec();
    dlg->deleteLater();
}

// ── slots ─────────────────────────────────────────────────────────────────────

void MainWindow::onTitleChanged(int id, const QString& newTitle) {
    auto tasks = m_repo.getByScope(m_activeScope);
    for (auto& t : tasks) {
        if (t.id == id) {
            t.title      = newTitle.toStdString();
            t.updated_at = DateHelper::now();
            m_repo.update(t);
            break;
        }
    }
}

void MainWindow::onScopeChangeRequested(int id, Scope newScope) {
    auto tasks = m_repo.getByScope(m_activeScope);
    for (auto& t : tasks) {
        if (t.id == id) {
            t.scope      = newScope;
            t.updated_at = DateHelper::now();
            m_repo.update(t);
            loadScope(m_activeScope);
            break;
        }
    }
}

// ── navigation ────────────────────────────────────────────────────────────────

void MainWindow::showHistory() {

    if (m_notesBtn) m_notesBtn->setChecked(false);
    m_historyActive = true;
    m_stack->setCurrentIndex(1);
    m_historyView->refresh();
    for (int i = 0; i < 5; ++i)
        if (m_scopeButtons[i]) m_scopeButtons[i]->setChecked(false);
    if (m_historyBtn) m_historyBtn->setChecked(true);
    if (m_statsBtn)   m_statsBtn->setChecked(false);
    if (m_fab) m_fab->hide();
    setWindowTitle("taskman — History");
}

void MainWindow::showStats() {
    if (m_notesBtn) m_notesBtn->setChecked(false);
    m_historyActive = false;
    m_stack->setCurrentIndex(2);
    m_statsView->refresh();
    for (int i = 0; i < 5; ++i)
        if (m_scopeButtons[i]) m_scopeButtons[i]->setChecked(false);
    if (m_historyBtn) m_historyBtn->setChecked(false);
    if (m_statsBtn)   m_statsBtn->setChecked(true);
    if (m_fab) m_fab->hide();
    setWindowTitle("taskman — Statistics");
}

// ── timer ─────────────────────────────────────────────────────────────────────

void MainWindow::buildMidnightTimer() {
    if (m_midnightTimer) {
        m_midnightTimer->stop();
        m_midnightTimer->deleteLater();
    }
    QDateTime now      = QDateTime::currentDateTime();
    QDateTime midnight = QDateTime(now.date().addDays(1), QTime(0, 0, 1));
    qint64 msUntil     = now.msecsTo(midnight);
    m_midnightTimer = new QTimer(this);
    m_midnightTimer->setSingleShot(true);
    connect(m_midnightTimer, &QTimer::timeout, this, &MainWindow::onMidnightTick);
    m_midnightTimer->start(msUntil);
}

void MainWindow::onMidnightTick() {
    m_repo.flushLateStatuses();
    if (!m_historyActive)
        loadScope(m_activeScope);
    else
        m_historyView->refresh();
    if (m_statsView) m_statsView->refresh();
    buildMidnightTimer();
}

// ── settings ──────────────────────────────────────────────────────────────────

void MainWindow::openSettings() {
    auto* dlg = new SettingsDialog(this);
    connect(dlg, &SettingsDialog::clearDatabaseRequested, this, [this, dlg]() {
        m_repo.clearAll();
        dlg->accept();
        loadScope(m_activeScope);
        if (m_historyActive) m_historyView->refresh();
        if (m_statsView) m_statsView->refresh();
    });
    dlg->exec();
    dlg->deleteLater();
}

// ── events ────────────────────────────────────────────────────────────────────

void MainWindow::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
        case Qt::Key_1: loadScope(Scope::Today);   return;
        case Qt::Key_2: loadScope(Scope::Week);    return;
        case Qt::Key_3: loadScope(Scope::Month);   return;
        case Qt::Key_4: loadScope(Scope::Year);    return;
        case Qt::Key_5: loadScope(Scope::Someday); return;
        default: break;
    }
    if (event->modifiers() == Qt::ControlModifier) {
        if (event->key() == Qt::Key_N) { openNewTaskDialog(); return; }
        if (event->key() == Qt::Key_Q) { close(); return; }
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);
    positionFab();
    if (m_fab) m_fab->raise();
}

void MainWindow::showNotes() {
    m_historyActive = false;
    m_stack->setCurrentIndex(3);
    m_notesView->refresh();
    for (int i = 0; i < 5; ++i)
        if (m_scopeButtons[i]) m_scopeButtons[i]->setChecked(false);
    if (m_historyBtn) m_historyBtn->setChecked(false);
    if (m_statsBtn)   m_statsBtn->setChecked(false);
    if (m_notesBtn)   m_notesBtn->setChecked(true);
    if (m_fab) m_fab->hide();
    setWindowTitle("taskman — Notes");
}