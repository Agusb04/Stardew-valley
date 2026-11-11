#include "ValueSelectorWidget.h"

#include <numeric>
#include <vector>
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
    layout->setSpacing(10);

    titleLabel = new QLabel(title, this);
    titleLabel->setStyleSheet("color: #4a1c03; font-weight: bold; font-size: 15px;");
    titleLabel->setFixedWidth(80);

    prevButton = new QPushButton("<", this);
    nextButton = new QPushButton(">", this);

    QString btnStyle = "QPushButton { background: #b87333; color: white; font-weight: bold; "
                       "border-radius: 4px; padding: 4px 10px; }"
                       "QPushButton:hover { background: #d98236; }";
    prevButton->setStyleSheet(btnStyle);
    nextButton->setStyleSheet(btnStyle);

    valueLabel = new QLabel(this);
    valueLabel->setStyleSheet("color: #4a1c03; font-weight: bold; font-size: 16px;");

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
