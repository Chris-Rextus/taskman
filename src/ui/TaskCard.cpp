// src/ui/TaskCard.cpp

#include "TaskCard.h"

#include <QContextMenuEvent>
#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QSizePolicy>
#include <QStyle>
#include <QTimer>

TaskCard::TaskCard(const Task& task, QWidget* parent)
    : QFrame(parent)
    , m_id(task.id)
    , m_scope(task.scope)
    , m_status(task.status)
    , m_due_date(task.due_date)
    , m_originalTitle(QString::fromStdString(task.title))
{
    setFrameShape(QFrame::NoFrame);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMinimumHeight(52);

    // pick initial card style
    if (task.status == Status::Done)
        setObjectName("TaskCardDone");
    else if (task.status == Status::Late)
        setObjectName("TaskCardLate");
    else
        setObjectName("TaskCard");

    // ── status dot ────────────────────────────────────────────────────────────
    m_dot = new QLabel(this);
    m_dot->setFixedSize(8, 8);
    m_dot->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    switch (task.status) {
        case Status::Done:    m_dot->setObjectName("dot-done");    break;
        case Status::Late:    m_dot->setObjectName("dot-late");    break;
        case Status::Pending: m_dot->setObjectName("dot-pending"); break;
    }

    // ── title ─────────────────────────────────────────────────────────────────
    m_titleLabel = new QLabel(QString::fromStdString(task.title), this);
    m_titleLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_titleLabel->setWordWrap(false);
    m_titleLabel->setObjectName(
        task.status == Status::Done ? "cardTitleDone" : "cardTitle");

    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setObjectName("cardTitleEdit");
    m_titleEdit->setText(QString::fromStdString(task.title));
    m_titleEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_titleEdit->hide();

    connect(m_titleEdit, &QLineEdit::returnPressed,
            this, &TaskCard::commitTitle);
    connect(m_titleEdit, &QLineEdit::editingFinished, this, [this]() {
        if (m_titleEdit->isVisible()) commitTitle();
    });

    // ── due date ──────────────────────────────────────────────────────────────
    m_dateLabel = new QLabel(this);
    m_dateLabel->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    if (!task.due_date.empty()) {
        QDate d = QDate::fromString(
            QString::fromStdString(task.due_date), Qt::ISODate);
        QString text = d.isValid() ? d.toString("MMM d") : QString();
        if (task.status == Status::Late) text = "⚑ " + text;
        m_dateLabel->setText(text);
        m_dateLabel->setObjectName(
            task.status == Status::Late ? "cardDateLate" : "cardDate");
    } else {
        m_dateLabel->setObjectName("cardDate");
    }

    // ── done button ───────────────────────────────────────────────────────────
    m_doneBtn = new QPushButton(this);
    m_doneBtn->setFixedHeight(28);
    m_doneBtn->setMinimumWidth(70);
    m_doneBtn->setCursor(Qt::PointingHandCursor);

    if (task.status == Status::Done) {
        m_doneBtn->setText("✓ Done");
        m_doneBtn->setObjectName("doneBtnDone");
        m_doneBtn->setEnabled(false);
    } else {
        m_doneBtn->setText("Done");
        m_doneBtn->setObjectName("doneBtn");
        connect(m_doneBtn, &QPushButton::clicked,
                this, &TaskCard::onDoneClicked);
    }

    // ── layout ────────────────────────────────────────────────────────────────
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(18, 0, 18, 0);
    layout->setSpacing(14);
    layout->setAlignment(Qt::AlignVCenter);

    layout->addWidget(m_dot,        0, Qt::AlignVCenter);
    layout->addWidget(m_titleLabel, 1, Qt::AlignVCenter);
    layout->addWidget(m_titleEdit,  1, Qt::AlignVCenter);
    layout->addWidget(m_dateLabel,  0, Qt::AlignVCenter);
    layout->addWidget(m_doneBtn,    0, Qt::AlignVCenter);
}

// ── helpers ───────────────────────────────────────────────────────────────────

void TaskCard::applyStyle(const char* card, const char* title, const char* dot) {
    setObjectName(card);
    m_titleLabel->setObjectName(title);
    m_dot->setObjectName(dot);

    style()->unpolish(this);
    style()->polish(this);
    m_titleLabel->style()->unpolish(m_titleLabel);
    m_titleLabel->style()->polish(m_titleLabel);
    m_dot->style()->unpolish(m_dot);
    m_dot->style()->polish(m_dot);

    update();
    m_titleLabel->update();
    m_dot->update();
}

// ── done animation ────────────────────────────────────────────────────────────

void TaskCard::onDoneClicked() {
    disconnect(m_doneBtn, &QPushButton::clicked,
               this, &TaskCard::onDoneClicked);

    m_doneBtn->setText("✓ Done");
    m_doneBtn->setObjectName("doneBtnDone");
    m_doneBtn->setEnabled(false);
    m_doneBtn->style()->unpolish(m_doneBtn);
    m_doneBtn->style()->polish(m_doneBtn);

    m_animStep  = 0;
    m_animTimer = new QTimer(this);
    m_animTimer->setInterval(55);
    connect(m_animTimer, &QTimer::timeout, this, &TaskCard::animationStep);
    m_animTimer->start();
}

void TaskCard::animationStep() {
    // flash sequence: ramp up to bright green, settle to soft permanent green
    struct Frame {
        const char* card;
        const char* title;
        const char* dot;
    };

    static const Frame frames[] = {
        { "TaskCardFlash1", "cardTitleFlash1", "dot-flash1" },
        { "TaskCardFlash2", "cardTitleFlash2", "dot-flash2" },
        { "TaskCardFlash3", "cardTitleFlash3", "dot-done"   },
        { "TaskCardFlash2", "cardTitleFlash2", "dot-done"   },
        { "TaskCardFlash1", "cardTitleFlash1", "dot-done"   },
        { "TaskCardDone",   "cardTitleDone",   "dot-done"   },
    };

    constexpr int kFrames = 6;

    if (m_animStep < kFrames) {
        auto& f = frames[m_animStep];
        applyStyle(f.card, f.title, f.dot);
        m_animStep++;
    } else {
        m_animTimer->stop();
        m_animTimer->deleteLater();
        m_animTimer = nullptr;
        // final settled state — permanently green card
        applyStyle("TaskCardDone", "cardTitleDone", "dot-done");
        emit doneToggled(m_id);
    }
}

// ── edit mode ─────────────────────────────────────────────────────────────────

void TaskCard::enterEditMode() {
    m_originalTitle = m_titleLabel->text();
    m_titleEdit->setText(m_originalTitle);
    m_titleLabel->hide();
    m_titleEdit->show();
    m_titleEdit->setFocus();
    m_titleEdit->selectAll();
}

void TaskCard::commitTitle() {
    QString newTitle = m_titleEdit->text().trimmed();
    m_titleEdit->hide();
    m_titleLabel->show();
    if (newTitle.isEmpty()) return;
    if (newTitle != m_originalTitle) {
        m_titleLabel->setText(newTitle);
        emit titleChanged(m_id, newTitle);
    }
}

void TaskCard::revertTitle() {
    m_titleEdit->setText(m_originalTitle);
    m_titleEdit->hide();
    m_titleLabel->show();
}

// ── events ────────────────────────────────────────────────────────────────────

void TaskCard::mouseDoubleClickEvent(QMouseEvent* event) {
    Q_UNUSED(event)
    if (m_status != Status::Done)
        enterEditMode();
}

void TaskCard::contextMenuEvent(QContextMenuEvent* event) {
    QMenu menu(this);
    menu.setObjectName("cardMenu");

    QAction* editAct = menu.addAction("Edit");
    QAction* doneAct = menu.addAction("Mark Done");
    doneAct->setEnabled(m_status != Status::Done);

    QMenu* moveMenu = menu.addMenu("Move to");
    struct { const char* label; Scope scope; } scopes[] = {
        { "Today",      Scope::Today   },
        { "This Week",  Scope::Week    },
        { "This Month", Scope::Month   },
        { "This Year",  Scope::Year    },
        { "Someday",    Scope::Someday },
    };
    for (auto& s : scopes) {
        if (s.scope == m_scope) continue;
        QAction* a = moveMenu->addAction(s.label);
        Scope target = s.scope;
        connect(a, &QAction::triggered, this, [this, target]() {
            emit scopeChangeRequested(m_id, target);
        });
    }

    menu.addSeparator();
    QAction* delAct = menu.addAction("Delete");

    QAction* chosen = menu.exec(event->globalPos());
    if (!chosen) return;

    if (chosen == editAct) emit editRequested(m_id);
    if (chosen == doneAct) onDoneClicked();
    if (chosen == delAct)  emit deleteRequested(m_id);
}