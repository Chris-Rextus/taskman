// src/ui/NoteCard.cpp

#include "NoteCard.h"

#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QStyle>
#include <QVBoxLayout>

NoteCard::NoteCard(const Note& note, QWidget* parent)
    : QFrame(parent)
    , m_id(note.id)
{
    setObjectName("NoteCard");
    setFrameShape(QFrame::NoFrame);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setCursor(Qt::PointingHandCursor);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 14);
    root->setSpacing(6);

    // title
    m_title = new QLabel(QString::fromStdString(note.title), this);
    m_title->setObjectName("noteCardTitle");
    m_title->setAttribute(Qt::WA_TransparentForMouseEvents);
    root->addWidget(m_title);

    // body preview — first 120 chars
    QString bodyFull = QString::fromStdString(note.body);
    QString preview  = bodyFull.length() > 120
        ? bodyFull.left(120).trimmed() + "…"
        : bodyFull;
    if (!preview.isEmpty()) {
        m_preview = new QLabel(preview, this);
        m_preview->setObjectName("noteCardPreview");
        m_preview->setWordWrap(true);
        m_preview->setAttribute(Qt::WA_TransparentForMouseEvents);
        root->addWidget(m_preview);
    }

    // date
    QString created = QString::fromStdString(note.created_at).left(10);
    QDate d = QDate::fromString(created, Qt::ISODate);
    m_date = new QLabel(d.toString("MMM d, yyyy"), this);
    m_date->setObjectName("noteCardDate");
    m_date->setAttribute(Qt::WA_TransparentForMouseEvents);
    root->addWidget(m_date);

    // measure natural height after layout
    adjustSize();
}

void NoteCard::setOpacity(qreal v) {
    m_opacity = v;
    update();
}

void NoteCard::paintEvent(QPaintEvent* event) {
    if (m_opacity >= 1.0) {
        QFrame::paintEvent(event);
        return;
    }
    QPainter p(this);
    p.setOpacity(m_opacity);
    QFrame::paintEvent(event);
}

void NoteCard::animateRemove() {
    // phase 1: slide right + fade out
    auto* slideAnim = new QPropertyAnimation(this, "pos", this);
    slideAnim->setDuration(220);
    slideAnim->setStartValue(pos());
    slideAnim->setEndValue(pos() + QPoint(width() + 40, 0));
    slideAnim->setEasingCurve(QEasingCurve::InCubic);

    auto* fadeAnim = new QPropertyAnimation(this, "opacity", this);
    fadeAnim->setDuration(220);
    fadeAnim->setStartValue(1.0);
    fadeAnim->setEndValue(0.0);

    // phase 2: collapse height to 0
    auto* collapseAnim = new QPropertyAnimation(this, "height", this);
    collapseAnim->setDuration(180);
    collapseAnim->setStartValue(height());
    collapseAnim->setEndValue(0);
    collapseAnim->setEasingCurve(QEasingCurve::InCubic);

    // run slide+fade in parallel, then collapse
    auto* group = new QSequentialAnimationGroup(this);
    auto* parallel = new QParallelAnimationGroup;
    parallel->addAnimation(slideAnim);
    parallel->addAnimation(fadeAnim);
    group->addAnimation(parallel);
    group->addAnimation(collapseAnim);

    connect(group, &QSequentialAnimationGroup::finished,
            this, [this]() {
                emit removeAnimationFinished(m_id);
            });

    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void NoteCard::mousePressEvent(QMouseEvent* event) {
    Q_UNUSED(event)
    emit clicked(m_id);
}

void NoteCard::enterEvent(QEnterEvent* event) {
    Q_UNUSED(event)
    setObjectName("NoteCardHover");
    style()->unpolish(this);
    style()->polish(this);
    update();
}

void NoteCard::leaveEvent(QEvent* event) {
    Q_UNUSED(event)
    setObjectName("NoteCard");
    style()->unpolish(this);
    style()->polish(this);
    update();
}