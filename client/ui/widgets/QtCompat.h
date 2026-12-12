#ifndef QT_COMPAT_H
#define QT_COMPAT_H

#include <QDropEvent>
#include <QMouseEvent>
#include <QPoint>
#include <QtGlobal>

// Qt6 movió la posición de los eventos de mouse/drop a position(). Qt5 expone localPos()/pos().
// Estos helpers mantienen el código compilable con ambos.

inline QPoint mouseEventPosition(const QMouseEvent& event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return event.position().toPoint();
#else
    return event.localPos().toPoint();
#endif
}

inline QPoint dropEventPosition(const QDropEvent& event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return event.position().toPoint();
#else
    return event.pos();
#endif
}

#endif  // QT_COMPAT_H
