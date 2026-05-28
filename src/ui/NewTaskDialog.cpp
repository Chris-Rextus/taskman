// src/ui/NewTaskDialog.cpp

#include "NewTaskDialog.h"
#include "core/DateHelper.h"

#include <QComboBox>
#include <QDate>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTextEdit>
#include <QVBoxLayout>

static const struct { const char* label; Scope scope; } kScopes[] = {
    { "Today",      Scope::Today   },
    { "This Week",  Scope::Week    },
    { "This Month", Scope::Month   },
    { "This Year",  Scope::Year    },
    { "Someday",    Scope::Someday },
};

NewTaskDialog::NewTaskDialog(Scope activeScope, QWidget* parent)
    : QDialog(parent)
{
    setObjectName("NewTaskDialog");
    setWindowTitle("New Task");
    setMinimumWidth(420);
    setModal(true);

    // ── fields ────────────────────────────────────────────────────────────────
    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setObjectName("dialogTitle");
    m_titleEdit->setPlaceholderText("Task title…");
    m_titleEdit->setMaxLength(200);

    m_descEdit = new QTextEdit(this);
    m_descEdit->setObjectName("dialogDesc");
    m_descEdit->setPlaceholderText("Description (optional)");
    m_descEdit->setFixedHeight(72);
    m_descEdit->setAcceptRichText(false);

    m_scopeCombo = new QComboBox(this);
    m_scopeCombo->setObjectName("dialogScope");
    for (auto& s : kScopes)
        m_scopeCombo->addItem(s.label);
    for (int i = 0; i < 5; ++i)
        if (kScopes[i].scope == activeScope) {
            m_scopeCombo->setCurrentIndex(i);
            break;
        }

    // ── manual date picker (Someday only) ─────────────────────────────────────
    m_dateRow = new QWidget(this);
    auto* dateHl = new QHBoxLayout(m_dateRow);
    dateHl->setContentsMargins(0, 0, 0, 0);
    dateHl->setSpacing(8);

    QDate today = QDate::currentDate();

    m_dayBox = new QSpinBox(m_dateRow);
    m_dayBox->setObjectName("dialogSpinBox");
    m_dayBox->setRange(1, 31);
    m_dayBox->setValue(today.day());
    m_dayBox->setPrefix("Day ");
    m_dayBox->setFixedWidth(90);

    m_monthBox = new QSpinBox(m_dateRow);
    m_monthBox->setObjectName("dialogSpinBox");
    m_monthBox->setRange(1, 12);
    m_monthBox->setValue(today.month());
    m_monthBox->setPrefix("Month ");
    m_monthBox->setFixedWidth(100);

    m_yearBox = new QSpinBox(m_dateRow);
    m_yearBox->setObjectName("dialogSpinBox");
    m_yearBox->setRange(today.year(), today.year() + 10);
    m_yearBox->setValue(today.year());
    m_yearBox->setPrefix("Year ");
    m_yearBox->setFixedWidth(100);

    dateHl->addWidget(m_dayBox);
    dateHl->addWidget(m_monthBox);
    dateHl->addWidget(m_yearBox);
    dateHl->addStretch(1);

    // ── buttons ───────────────────────────────────────────────────────────────
    m_buttons = new QDialogButtonBox(this);
    m_okBtn   = m_buttons->addButton("Add Task", QDialogButtonBox::AcceptRole);
    m_buttons->addButton(QDialogButtonBox::Cancel);
    m_okBtn->setObjectName("dialogOk");
    m_okBtn->setEnabled(false);

    connect(m_titleEdit, &QLineEdit::textChanged, this, [this](const QString& t) {
        m_okBtn->setEnabled(!t.trimmed().isEmpty());
    });
    connect(m_buttons, &QDialogButtonBox::accepted, this, &NewTaskDialog::onAccepted);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_scopeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &NewTaskDialog::onScopeChanged);

    // ── layout ────────────────────────────────────────────────────────────────
    auto* form = new QFormLayout;
    form->setSpacing(10);
    form->setContentsMargins(0, 0, 0, 0);
    form->addRow("Title",       m_titleEdit);
    form->addRow("Description", m_descEdit);
    form->addRow("Scope",       m_scopeCombo);

    m_dateRowLabel = new QLabel("Schedule for", this);
    form->addRow(m_dateRowLabel, m_dateRow);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 20);
    root->setSpacing(16);
    root->addLayout(form);
    root->addWidget(m_buttons);

    updateDateVisibility(activeScope);
}

void NewTaskDialog::onScopeChanged(int index) {
    updateDateVisibility(kScopes[index].scope);
}

void NewTaskDialog::updateDateVisibility(Scope scope) {
    bool show = (scope == Scope::Someday);
    m_dateRow->setVisible(show);
    m_dateRowLabel->setVisible(show);
}

void NewTaskDialog::populate(const Task& task) {
    m_editMode = true;
    m_editId   = task.id;
    setWindowTitle("Edit Task");
    m_okBtn->setText("Save Changes");
    m_okBtn->setEnabled(true);

    m_titleEdit->setText(QString::fromStdString(task.title));
    m_descEdit->setPlainText(QString::fromStdString(task.description));

    for (int i = 0; i < 5; ++i)
        if (kScopes[i].scope == task.scope) {
            m_scopeCombo->setCurrentIndex(i);
            break;
        }

    if (!task.due_date.empty() && task.scope == Scope::Someday) {
        QDate d = QDate::fromString(
            QString::fromStdString(task.due_date), Qt::ISODate);
        if (d.isValid()) {
            m_dayBox->setValue(d.day());
            m_monthBox->setValue(d.month());
            m_yearBox->setValue(d.year());
        }
    }

    updateDateVisibility(task.scope);
}

void NewTaskDialog::onAccepted() {
    Task t;
    t.title       = m_titleEdit->text().trimmed().toStdString();
    t.description = m_descEdit->toPlainText().trimmed().toStdString();
    t.scope       = kScopes[m_scopeCombo->currentIndex()].scope;
    t.created_at  = DateHelper::now();
    t.updated_at  = DateHelper::now();

    if (t.scope == Scope::Someday) {
        // build date from spinboxes, clamp day to valid range for that month
        int y = m_yearBox->value();
        int mo = m_monthBox->value();
        int d  = qMin(m_dayBox->value(), QDate(y, mo, 1).daysInMonth());
        QDate picked(y, mo, d);
        t.due_date = picked.isValid()
            ? picked.toString(Qt::ISODate).toStdString()
            : "";
    }
    // for all other scopes, leave due_date empty — create() will auto-fill it

    if (m_editMode) {
        t.id = m_editId;
        emit taskUpdated(t);
    } else {
        emit taskCreated(t);
    }
    accept();
}