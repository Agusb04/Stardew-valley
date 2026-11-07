#ifndef VALUE_SELECTOR_WIDGET_H
#define VALUE_SELECTOR_WIDGET_H

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QWidget>
#include <vector>


class ValueSelectorWidget: public QWidget {
    Q_OBJECT

public:
    // Constructor para rangos secuenciales continuos (0 a totalOptions - 1)
    ValueSelectorWidget(const QString& title, int totalOptions, int initialValue = 0,
                        QWidget* parent = nullptr);

    // Constructor para un conjunto explícito de valores válidos (p. ej. peinados)
    ValueSelectorWidget(const QString& title, const std::vector<int>& validValues,
                        int initialIndex = 0, QWidget* parent = nullptr);

    int currentValue() const;
    void setValue(int value);

signals:
    void valueChanged(int newValue);

private slots:
    void onPrevious();
    void onNext();

private:
    void setupUI(const QString& title);
    void updateDisplay();

    std::vector<int> values;
    int currentIndex = 0;

    QLabel* titleLabel = nullptr;
    QLabel* valueLabel = nullptr;
    QPushButton* prevButton = nullptr;
    QPushButton* nextButton = nullptr;
};

#endif  // VALUE_SELECTOR_WIDGET_H
