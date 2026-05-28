// src/ui/TaskCard.h

#pragma once
#include "model/Task.h"

#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>
#include <QString>

class TaskCard : public QFrame {
    Q_OBJECT

public:
    explicit TaskCard(const Task& task, QWidget* parent = nullptr);
    int taskId() const { return m_id; }

signals:
    void doneToggled(int id);
    void titleChanged(int id, const QString& newTitle);
    void deleteRequested(int id);
    void scopeChangeRequested(int id, Scope newScope);
    void editRequested(int id);

protected:
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;

private slots:
    void commitTitle();
    void revertTitle();
    void onDoneClicked();
    void animationStep();

private:
    void enterEditMode();
    void applyStyle(const char* card, const char* title, const char* dot);

    int         m_id;
    Scope       m_scope;
    Status      m_status;
    std::string m_due_date;
    QString     m_originalTitle;

    int         m_animStep  = 0;
    QTimer*     m_animTimer = nullptr;

    QLabel*      m_dot        = nullptr;
    QLabel*      m_titleLabel = nullptr;
    QLineEdit*   m_titleEdit  = nullptr;
    QLabel*      m_dateLabel  = nullptr;
    QPushButton* m_doneBtn    = nullptr;
};