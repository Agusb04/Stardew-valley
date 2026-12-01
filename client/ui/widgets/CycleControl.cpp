#include "CycleControl.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSizePolicy>
#include <QtGlobal>
#include <algorithm>
#include <utility>

#include "ui/widgets/UiTheme.h"

CycleControl::CycleControl(const QString& title, int count, int index, Formatter formatter,
                           QWidget* parent):
        QWidget(parent), formatter_(std::move(formatter)) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    titleLabel_ = new QLabel(title, this);
    prevButton_ = new QPushButton(QStringLiteral("‹"), this);
    nextButton_ = new QPushButton(QStringLiteral("›"), this);
    valueLabel_ = new QLabel(this);

    layout->addWidget(titleLabel_);
    layout->addWidget(prevButton_);
    layout->addWidget(valueLabel_);
    layout->addWidget(nextButton_);

    connect(prevButton_, &QPushButton::clicked, this, &CycleControl::previous);
    connect(nextButton_, &QPushButton::clicked, this, &CycleControl::next);

    setCount(count, index);
}

void CycleControl::setCount(int count, int index) {
    count_ = std::max(0, count);
    setCurrentIndex(index);
}

void CycleControl::setCurrentIndex(int index) {
    index_ = qBound(0, index, qMax(0, count_ - 1));
    updateDisplay();
}

void CycleControl::setFormatter(Formatter formatter) {
    formatter_ = std::move(formatter);
    updateDisplay();
}

void CycleControl::setArrowStyle(const QString& style) {
    prevButton_->setStyleSheet(style);
    nextButton_->setStyleSheet(style);
}

void CycleControl::configureTitle(int size, int width) {
    titleLabel_->setFixedWidth(width);
    UiTheme::applyLabel(titleLabel_, size, true);
}

void CycleControl::configureValue(int size, int width, bool fixedWidth, bool layoutCentered) {
    UiTheme::applyLabel(valueLabel_, size, true);
    if (fixedWidth) {
        valueLabel_->setFixedWidth(width);
        valueLabel_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    } else {
        valueLabel_->setMinimumWidth(width);
    }
    if (layoutCentered) {
        // Ajusta la alineación del ítem existente: reinsertarlo cambiaría el orden ‹ valor ›.
        layout()->setAlignment(valueLabel_, Qt::AlignCenter);
    }
}

void CycleControl::centerValueText() { valueLabel_->setAlignment(Qt::AlignCenter); }

void CycleControl::setSpacing(int spacing) {
    if (auto* layout = qobject_cast<QHBoxLayout*>(this->layout())) {
        layout->setSpacing(spacing);
    }
}

void CycleControl::setTitleTooltip(bool enabled) {
    titleLabel_->setToolTip(enabled ? titleLabel_->text() : QString());
}

void CycleControl::previous() {
    if (count_ <= 0) {
        return;
    }
    index_ = (index_ - 1 + count_) % count_;
    updateDisplay();
    emit indexChanged(index_);
}

void CycleControl::next() {
    if (count_ <= 0) {
        return;
    }
    index_ = (index_ + 1) % count_;
    updateDisplay();
    emit indexChanged(index_);
}

void CycleControl::updateDisplay() {
    valueLabel_->setText(formatter_ ? formatter_(index_) : QString());
}
