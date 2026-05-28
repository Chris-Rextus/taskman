// src/ui/NoteDialog.cpp

#include "NoteDialog.h"
#include "core/DateHelper.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QVBoxLayout>

NoteDialog::NoteDialog(QWidget* parent)
    : QDialog(parent)
{
    setObjectName("NoteDialog");
    setWindowTitle("New Note");
    setMinimumWidth(480);
    setMinimumHeight(320);
    setModal(true);

    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setObjectName("dialogTitle");
    m_titleEdit->setPlaceholderText("Note title…");
    m_titleEdit->setMaxLength(200);

    m_bodyEdit = new QTextEdit(this);
    m_bodyEdit->setObjectName("noteDialogBody");
    m_bodyEdit->setPlaceholderText("Write your note here…");
    m_bodyEdit->setAcceptRichText(false);

    auto* buttons = new QDialogButtonBox(this);
    m_okBtn = buttons->addButton("Save Note", QDialogButtonBox::AcceptRole);
    buttons->addButton(QDialogButtonBox::Cancel);
    m_okBtn->setObjectName("dialogOk");
    m_okBtn->setEnabled(false);

    connect(m_titleEdit, &QLineEdit::textChanged, this, [this](const QString& t) {
        m_okBtn->setEnabled(!t.trimmed().isEmpty());
    });
    connect(buttons, &QDialogButtonBox::accepted, this, &NoteDialog::onAccepted);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* form = new QFormLayout;
    form->setSpacing(10);
    form->setContentsMargins(0, 0, 0, 0);
    form->addRow("Title", m_titleEdit);
    form->addRow("Note",  m_bodyEdit);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 20);
    root->setSpacing(16);
    root->addLayout(form);
    root->addWidget(buttons);
}

void NoteDialog::populate(const Note& note) {
    m_editMode = true;
    m_editId   = note.id;
    setWindowTitle("Edit Note");
    m_okBtn->setText("Save Changes");
    m_okBtn->setEnabled(true);
    m_titleEdit->setText(QString::fromStdString(note.title));
    m_bodyEdit->setPlainText(QString::fromStdString(note.body));
}

void NoteDialog::onAccepted() {
    Note n;
    n.title      = m_titleEdit->text().trimmed().toStdString();
    n.body       = m_bodyEdit->toPlainText().trimmed().toStdString();
    n.created_at = DateHelper::now();
    n.updated_at = DateHelper::now();

    if (m_editMode) {
        n.id = m_editId;
        emit noteUpdated(n);
    } else {
        emit noteCreated(n);
    }
    accept();
}