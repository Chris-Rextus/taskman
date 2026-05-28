// src/ui/NotesView.cpp

#include "NotesView.h"
#include "NoteCard.h"
#include "NoteDialog.h"
#include "core/DateHelper.h"

#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QVBoxLayout>

NotesView::NotesView(NoteRepository& repo, QWidget* parent)
    : QWidget(parent)
    , m_repo(repo)
{
    setObjectName("notesView");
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

// ── list page ─────────────────────────────────────────────────────────────────

void NotesView::buildListPage() {
    m_listPage = new QWidget;
    m_listPage->setObjectName("notesView");

    auto* root = new QVBoxLayout(m_listPage);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // header bar
    auto* bar = new QWidget(m_listPage);
    bar->setObjectName("historyFilterBar");
    auto* hl  = new QHBoxLayout(bar);
    hl->setContentsMargins(40, 20, 40, 16);

    auto* title = new QLabel("Notes", bar);
    title->setObjectName("historyTitle");
    hl->addWidget(title, 1);
    root->addWidget(bar);

    auto* sep = new QFrame(m_listPage);
    sep->setObjectName("historySep");
    sep->setFrameShape(QFrame::HLine);
    sep->setFixedHeight(1);
    root->addWidget(sep);

    // card container inside scroll area
    m_cardContainer = new QWidget;
    m_cardContainer->setObjectName("cardContainer");

    m_cardLayout = new QVBoxLayout(m_cardContainer);
    m_cardLayout->setContentsMargins(40, 28, 40, 88);
    m_cardLayout->setSpacing(10);
    m_cardLayout->addStretch(1);

    m_scrollArea = new QScrollArea(m_listPage);
    m_scrollArea->setObjectName("mainScrollArea");
    m_scrollArea->setWidget(m_cardContainer);
    m_scrollArea->setWidgetResizable(true);
    m_scrollArea->setFrameShape(QFrame::NoFrame);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    root->addWidget(m_scrollArea, 1);

    // FAB
    m_fab = new QPushButton("+", m_listPage);
    m_fab->setObjectName("fab");
    m_fab->setFixedSize(52, 52);
    m_fab->setCursor(Qt::PointingHandCursor);
    connect(m_fab, &QPushButton::clicked, this, &NotesView::openNewNote);
}

void NotesView::buildDetailPage() {
    m_detailPage = new QWidget;
    m_detailPage->setObjectName("notesView");

    auto* root = new QVBoxLayout(m_detailPage);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // header
    auto* bar = new QWidget(m_detailPage);
    bar->setObjectName("historyFilterBar");
    auto* hl  = new QHBoxLayout(bar);
    hl->setContentsMargins(40, 20, 40, 16);
    hl->setSpacing(12);

    auto* backBtn = new QPushButton("← Back", bar);
    backBtn->setObjectName("statsBackBtn");
    backBtn->setFixedHeight(30);
    connect(backBtn, &QPushButton::clicked, this, &NotesView::showList);
    hl->addWidget(backBtn);

    m_detailTitle = new QLabel(bar);
    m_detailTitle->setObjectName("noteDetailTitle");
    hl->addWidget(m_detailTitle, 1);

    // edit + delete buttons
    auto* editBtn = new QPushButton("Edit", bar);
    editBtn->setObjectName("noteDetailEditBtn");
    editBtn->setFixedHeight(30);
    hl->addWidget(editBtn);

    auto* delBtn = new QPushButton("Delete", bar);
    delBtn->setObjectName("noteDetailDeleteBtn");
    delBtn->setFixedHeight(30);
    hl->addWidget(delBtn);

    root->addWidget(bar);

    auto* sep = new QFrame(m_detailPage);
    sep->setObjectName("historySep");
    sep->setFrameShape(QFrame::HLine);
    sep->setFixedHeight(1);
    root->addWidget(sep);

    // detail content scroll
    auto* scroll = new QScrollArea(m_detailPage);
    scroll->setObjectName("mainScrollArea");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidgetResizable(true);

    auto* content = new QWidget;
    content->setObjectName("cardContainer");
    auto* cl = new QVBoxLayout(content);
    cl->setContentsMargins(40, 28, 40, 40);
    cl->setSpacing(16);

    m_detailDate = new QLabel(content);
    m_detailDate->setObjectName("noteDetailDate");
    cl->addWidget(m_detailDate);

    auto* bodyFrame = new QFrame(content);
    bodyFrame->setObjectName("noteDetailBodyFrame");
    auto* bl = new QVBoxLayout(bodyFrame);
    bl->setContentsMargins(20, 16, 20, 16);

    m_detailBody = new QLabel(content);
    m_detailBody->setObjectName("noteDetailBody");
    m_detailBody->setWordWrap(true);
    m_detailBody->setTextInteractionFlags(Qt::TextSelectableByMouse);
    bl->addWidget(m_detailBody);
    cl->addWidget(bodyFrame);
    cl->addStretch(1);

    scroll->setWidget(content);
    root->addWidget(scroll, 1);

    // wire edit/delete after m_detailNoteId is set
    connect(editBtn, &QPushButton::clicked, this, [this]() {
        auto notes = m_repo.getAll();
        for (auto& n : notes) {
            if (n.id == m_detailNoteId) {
                auto* dlg = new NoteDialog(this);
                dlg->populate(n);
                connect(dlg, &NoteDialog::noteUpdated, this, [this](Note n) {
                    n.updated_at = DateHelper::now();
                    m_repo.update(n);
                    showList();
                    populateList();
                });
                dlg->exec();
                dlg->deleteLater();
                break;
            }
        }
    });

    connect(delBtn, &QPushButton::clicked, this, [this]() {
        deleteNote(m_detailNoteId);
    });
}

// ── positioning ───────────────────────────────────────────────────────────────

void NotesView::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    if (m_fab && m_listPage) {
        m_fab->move(m_listPage->width()  - m_fab->width()  - 28,
                    m_listPage->height() - m_fab->height() - 28);
        m_fab->raise();
    }
}

void NotesView::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (m_fab && m_listPage) {
        m_fab->move(m_listPage->width()  - m_fab->width()  - 28,
                    m_listPage->height() - m_fab->height() - 28);
        m_fab->raise();
    }
}

// ── data ──────────────────────────────────────────────────────────────────────

void NotesView::refresh() {
    populateList();
}

void NotesView::clearList() {
    while (m_cardLayout->count() > 1) {
        QLayoutItem* item = m_cardLayout->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
}

void NotesView::populateList() {
    clearList();
    auto notes = m_repo.getAll();

    if (notes.empty()) {
        auto* empty = new QLabel("No notes yet. Press + to create one.", m_cardContainer);
        empty->setObjectName("historyEmpty");
        empty->setAlignment(Qt::AlignCenter);
        m_cardLayout->insertWidget(0, empty);
        return;
    }

    int pos = 0;
    for (auto& n : notes) {
        auto* card = new NoteCard(n, m_cardContainer);
        m_cardLayout->insertWidget(pos++, card);
        connect(card, &NoteCard::clicked,
                this, &NotesView::openNote);
        connect(card, &NoteCard::removeAnimationFinished,
                this, [this](int id) {
                    m_repo.remove(id);
                    populateList();
                });
    }
}

void NotesView::showList() {
    m_stack->setCurrentIndex(0);
    populateList();
}

// ── actions ───────────────────────────────────────────────────────────────────

void NotesView::openNewNote() {
    auto* dlg = new NoteDialog(this);
    connect(dlg, &NoteDialog::noteCreated, this, [this](Note n) {
        m_repo.create(n);
        populateList();
    });
    dlg->exec();
    dlg->deleteLater();
}

void NotesView::openNote(int id) {
    auto notes = m_repo.getAll();
    for (auto& n : notes) {
        if (n.id == id) {
            populateDetail(n);
            m_stack->setCurrentIndex(1);
            return;
        }
    }
}

void NotesView::populateDetail(const Note& note) {
    m_detailNoteId = note.id;
    m_detailTitle->setText(QString::fromStdString(note.title));

    QString created = QString::fromStdString(note.created_at).left(10);
    QDate d = QDate::fromString(created, Qt::ISODate);
    m_detailDate->setText("Created " + d.toString("dddd, MMMM d yyyy"));

    m_detailBody->setText(QString::fromStdString(note.body));
}

void NotesView::deleteNote(int id) {
    // find the card and trigger its removal animation
    for (int i = 0; i < m_cardLayout->count(); ++i) {
        auto* item = m_cardLayout->itemAt(i);
        if (!item || !item->widget()) continue;
        auto* card = qobject_cast<NoteCard*>(item->widget());
        if (card && card->noteId() == id) {
            if (m_stack->currentIndex() == 1)
                showList();
            card->animateRemove();
            return;
        }
    }
    // if not on list page, delete directly
    m_repo.remove(id);
    showList();
}