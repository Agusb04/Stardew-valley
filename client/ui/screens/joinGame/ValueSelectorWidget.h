#ifndef VALUE_SELECTOR_WIDGET_H
#define VALUE_SELECTOR_WIDGET_H
#pragma once

#include <vector>

#include "CycleControl.h"

class ValueSelectorWidget: public CycleControl {
    Q_OBJECT

public:
    // Constructor para rangos secuenciales continuos (0 a totalOptions - 1).
    ValueSelectorWidget(const QString& title, int totalOptions, int initialValue = 0,
                        QWidget* parent = nullptr);

    // Constructor para un conjunto explícito de valores válidos (p. ej. peinados).
    ValueSelectorWidget(const QString& title, const std::vector<int>& validValues,
                        int initialIndex = 0, QWidget* parent = nullptr);

    int currentValue() const;
    void setValue(int value);

signals:
    void valueChanged(int newValue);

private slots:
    void onIndexChanged(int index);

private:
    void applyStyle();
    void connectChanges();

    std::vector<int> values;
};

#endif  // VALUE_SELECTOR_WIDGET_H
