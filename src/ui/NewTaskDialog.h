// src/ui/NewTaskDialog.h

#pragma once
#include "model/Task.h"

#include <QDialog>

QT_BEGIN_NAMESPACE
class QLineEdit;
class QTextEdit;
class QSpinBox;
class QWidget;
class QComboBox;
class QDialogButtonBox;
class QPushButton;
class QLabel;
QT_END_NAMESPACE

class NewTaskDialog : public QDialog {
    Q_OBJECT

public:
    explicit NewTaskDialog(Scope activeScope, QWidget* parent = nullptr);
    void populate(const Task& task);
    bool isEditMode() const { return m_editMode; }

signals:
    void taskCreated(Task task);
    void taskUpdated(Task task);

private slots:
    void onAccepted();
    void onScopeChanged(int index);

private:
    void updateDateVisibility(Scope scope);

    bool m_editMode = false;
    int  m_editId   = 0;

    QLineEdit*        m_titleEdit    = nullptr;
    QTextEdit*        m_descEdit     = nullptr;
    QComboBox*        m_scopeCombo   = nullptr;

    // manual date picker (only shown for Someday)
    QWidget*          m_dateRow      = nullptr;
    QSpinBox*         m_dayBox       = nullptr;
    QSpinBox*         m_monthBox     = nullptr;
    QSpinBox*         m_yearBox      = nullptr;
    QLabel*           m_dateRowLabel = nullptr;

    QDialogButtonBox* m_buttons      = nullptr;
    QPushButton*      m_okBtn        = nullptr;
};