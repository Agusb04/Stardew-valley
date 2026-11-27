#include "ValueSelectorWidget.h"

#include <numeric>
#include <vector>

#include "ui/utils/UiTheme.h"
ValueSelectorWidget::ValueSelectorWidget(const QString& title, int totalOptions, int initialValue,
                                         QWidget* parent):
        QWidget(parent) {
    values.resize(totalOptions > 0 ? totalOptions : 1);
    std::iota(values.begin(), values.end(), 0);
    currentIndex = (initialValue >= 0 && initialValue < static_cast<int>(values.size())) ?
                           initialValue :
                           0;
    setupUI(title);
}

ValueSelectorWidget::ValueSelectorWidget(const QString& title, const std::vector<int>& validValues,
                                         int initialIndex, QWidget* parent):
        QWidget(parent), values(validValues) {
    if (values.empty()) {
        values.push_back(0);
    }
    currentIndex = (initialIndex >= 0 && initialIndex < static_cast<int>(values.size())) ?
                           initialIndex :
                           0;
    setupUI(title);
}

void ValueSelectorWidget::setupUI(const QString& title) {
    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    titleLabel = new QLabel(title, this);
    UiTheme::applyLabel(titleLabel, 15, true);
    titleLabel->setFixedWidth(110);
    titleLabel->setToolTip(title);

    prevButton = new QPushButton("‹", this);
    nextButton = new QPushButton("›", this);

    QString btnStyle = QString("QPushButton { background: #b87333; color: white; %1 "
                               "border-radius: 4px; padding: 4px 10px; }"
                               "QPushButton:hover { background: #d98236; }")
                               .arg(UiTheme::fontDeclaration(14, true));
    prevButton->setStyleSheet(btnStyle);
    nextButton->setStyleSheet(btnStyle);

    valueLabel = new QLabel(this);
    UiTheme::applyLabel(valueLabel, 16, true);
    valueLabel->setFixedWidth(64);
    valueLabel->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    layout->addWidget(titleLabel);
    layout->addWidget(prevButton);
    layout->addWidget(valueLabel, 0, Qt::AlignCenter);
    layout->addWidget(nextButton);

    connect(prevButton, &QPushButton::clicked, this, &ValueSelectorWidget::onPrevious);
    connect(nextButton, &QPushButton::clicked, this, &ValueSelectorWidget::onNext);

    updateDisplay();
}

int ValueSelectorWidget::currentValue() const {
    if (values.empty())
        return 0;
    return values[currentIndex];
}

void ValueSelectorWidget::setValue(int val) {
    for (size_t i = 0; i < values.size(); ++i) {
        if (values[i] == val) {
            currentIndex = static_cast<int>(i);
            updateDisplay();
            return;
        }
    }
}

void ValueSelectorWidget::onPrevious() {
    if (values.empty())
        return;
    int size = static_cast<int>(values.size());
    currentIndex = (currentIndex - 1 + size) % size;
    updateDisplay();
    emit valueChanged(currentValue());
}

void ValueSelectorWidget::onNext() {
    if (values.empty())
        return;
    currentIndex = (currentIndex + 1) % static_cast<int>(values.size());
    updateDisplay();
    emit valueChanged(currentValue());
}

void ValueSelectorWidget::updateDisplay() {
    // Muestra 1-based index amigable para el usuario
    valueLabel->setText(QString::number(currentIndex + 1));
}
