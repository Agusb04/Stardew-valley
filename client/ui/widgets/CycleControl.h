#ifndef CYCLE_CONTROL_H
#define CYCLE_CONTROL_H
#pragma once

#include <QString>
#include <QWidget>
#include <functional>

class QLabel;
class QPushButton;

// Mecánica común de los selectores ‹ valor ›: índice circular, layout y flechas.
// Cada selector elige cómo formatear el valor y con qué estilo pintarse.
class CycleControl: public QWidget {
    Q_OBJECT

public:
    using Formatter = std::function<QString(int)>;

    CycleControl(const QString& title, int count, int index, Formatter formatter,
                 QWidget* parent = nullptr);

    void setCount(int count, int index);
    void setCurrentIndex(int index);
    int currentIndex() const { return index_; }
    int count() const { return count_; }

    void setFormatter(Formatter formatter);
    void setArrowStyle(const QString& style);
    void configureTitle(int size, int width);
    void configureValue(int size, int width, bool fixedWidth, bool layoutCentered);
    void centerValueText();
    void setSpacing(int spacing);
    void setTitleTooltip(bool enabled);

signals:
    void indexChanged(int index);

protected:
    void previous();
    void next();
    QLabel* valueLabel() const { return valueLabel_; }

private:
    void updateDisplay();

    int count_ = 0;
    int index_ = 0;
    Formatter formatter_;
    QLabel* titleLabel_ = nullptr;
    QLabel* valueLabel_ = nullptr;
    QPushButton* prevButton_ = nullptr;
    QPushButton* nextButton_ = nullptr;
};

#endif  // CYCLE_CONTROL_H
