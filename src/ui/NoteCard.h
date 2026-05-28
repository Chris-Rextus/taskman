// src/ui/NoteCard.h

#pragma once
#include "model/Note.h"

#include <QFrame>
#include <QLabel>
#include <QPropertyAnimation>

class NoteCard : public QFrame {
    Q_OBJECT
    Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity)
    Q_PROPERTY(int   height  READ height  WRITE setFixedHeight)

public:
    explicit NoteCard(const Note& note, QWidget* parent = nullptr);
    int noteId() const { return m_id; }

    qreal opacity() const { return m_opacity; }
    void  setOpacity(qreal v);

    void animateRemove();

signals:
    void clicked(int id);
    void removeAnimationFinished(int id);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    int    m_id;
    qreal  m_opacity = 1.0;

    QLabel* m_title   = nullptr;
    QLabel* m_preview = nullptr;
    QLabel* m_date    = nullptr;
};