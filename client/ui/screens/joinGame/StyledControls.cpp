#include "StyledControls.h"

#include <QColor>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPushButton>

#include "ui/utils/UiTheme.h"

namespace {
const QString ARROW_STYLE = QString("QPushButton { background: #b87333; color: #fff2c0; %1 "
                                    "border-radius: 4px; padding: 2px 8px; }"
                                    "QPushButton:hover { background: #d98236; }")
                                    .arg(UiTheme::fontDeclaration(16, true));
}

StyledCycle::StyledCycle(const QString& label, const QStringList& options, int index,
                         QWidget* parent):
        QWidget(parent), options_(options) {
    index_ = qBound(0, index, qMax(0, options_.size() - 1));
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    auto* title = new QLabel(label, this);
    title->setFixedWidth(110);
    UiTheme::applyLabel(title, 14, true);
    layout->addWidget(title);

    auto* previousButton = new QPushButton("‹", this);
    auto* nextButton = new QPushButton("›", this);
    previousButton->setStyleSheet(ARROW_STYLE);
    nextButton->setStyleSheet(ARROW_STYLE);

    valueLabel = new QLabel(this);
    valueLabel->setMinimumWidth(90);
    valueLabel->setAlignment(Qt::AlignCenter);
    UiTheme::applyLabel(valueLabel, 14, true);

    layout->addWidget(previousButton);
    layout->addWidget(valueLabel);
    layout->addWidget(nextButton);

    connect(previousButton, &QPushButton::clicked, this, &StyledCycle::previous);
    connect(nextButton, &QPushButton::clicked, this, &StyledCycle::next);
    updateLabel();
}

void StyledCycle::setOptions(const QStringList& options, int index) {
    options_ = options;
    index_ = qBound(0, index, qMax(0, options_.size() - 1));
    updateLabel();
}

void StyledCycle::setCurrentIndex(int index) {
    index_ = qBound(0, index, qMax(0, options_.size() - 1));
    updateLabel();
}

QString StyledCycle::currentText() const {
    return index_ >= 0 && index_ < options_.size() ? options_[index_] : QString();
}

void StyledCycle::updateLabel() { valueLabel->setText(currentText()); }

void StyledCycle::previous() {
    if (options_.isEmpty()) {
        return;
    }
    index_ = (index_ - 1 + options_.size()) % options_.size();
    updateLabel();
    emit valueChanged(index_);
}

void StyledCycle::next() {
    if (options_.isEmpty()) {
        return;
    }
    index_ = (index_ + 1) % options_.size();
    updateLabel();
    emit valueChanged(index_);
}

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
