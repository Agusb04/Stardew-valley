#include "StyledControls.h"

#include <QColor>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPushButton>

#include "ui/widgets/UiTheme.h"

namespace {

CycleControl::Formatter textFormatter(const QStringList& options) {
    return [options](int index) {
        return index >= 0 && index < options.size() ? options[index] : QString();
    };
}

}  // namespace

StyledCycle::StyledCycle(const QString& label, const QStringList& options, int index,
                         QWidget* parent):
        CycleControl(label, options.size(), index, textFormatter(options), parent),
        options_(options) {
    setArrowStyle(UiTheme::arrowButtonStyle(16, QString::fromLatin1(UiTheme::CREAM), "2px 8px"));
    configureTitle(14, 110);
    configureValue(14, 90, false, false);
    centerValueText();
    setSpacing(8);
    connect(this, &CycleControl::indexChanged, this, &StyledCycle::onIndexChanged);
}

void StyledCycle::setOptions(const QStringList& options, int index) {
    options_ = options;
    setFormatter(textFormatter(options));
    setCount(options.size(), index);
}

QString StyledCycle::currentText() const {
    return currentIndex() >= 0 && currentIndex() < options_.size() ? options_[currentIndex()] :
                                                                     QString();
}

void StyledCycle::onIndexChanged(int index) { emit valueChanged(index); }

StyledCheckBox::StyledCheckBox(const QString& label, QWidget* parent):
        QWidget(parent), label_(label) {
    setFixedSize(270, 34);
    setCursor(Qt::PointingHandCursor);
}

void StyledCheckBox::setChecked(bool checked) {
    if (checked_ == checked) {
        return;
    }
    checked_ = checked;
    update();
    emit toggled(checked_);
}

void StyledCheckBox::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, false);

    const QRect box(0, 4, 24, 24);
    painter.fillRect(box, checked_ ? QColor("#d98236") : QColor("#fff2d0"));
    painter.setPen(QPen(QColor("#b87333"), 2));
    painter.drawRoundedRect(box, 5, 5);

    if (checked_) {
        painter.setPen(QPen(QColor("#fff2c0"), 3));
        painter.drawLine(box.left() + 5, box.center().y(), box.center().x() - 1, box.bottom() - 5);
        painter.drawLine(box.center().x() - 1, box.bottom() - 5, box.right() - 4, box.top() + 6);
    }

    const QFont font = UiTheme::font(13, true);
    painter.setFont(font);
    painter.setPen(QColor("#4a1c03"));
    painter.drawText(34, 0, width() - 34, height(), Qt::AlignLeft | Qt::AlignVCenter, label_);
}

void StyledCheckBox::mousePressEvent(QMouseEvent*) { setChecked(!checked_); }
