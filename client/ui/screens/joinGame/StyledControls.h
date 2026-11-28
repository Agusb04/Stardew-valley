#ifndef STYLED_CONTROLS_H
#define STYLED_CONTROLS_H
#pragma once

#include <QStringList>
#include <QWidget>

#include "CycleControl.h"

// Selector circular ‹ valor › con la misma estética que los selectores de apariencia.
class StyledCycle: public CycleControl {
    Q_OBJECT

public:
    StyledCycle(const QString& label, const QStringList& options, int index = 0,
                QWidget* parent = nullptr);

    void setOptions(const QStringList& options, int index = 0);
    QString currentText() const;

signals:
    void valueChanged(int index);

private slots:
    void onIndexChanged(int index);

private:
    QStringList options_;
};

// Checkbox_custom: casilla redondeada naranja/pergamino con tilde y etiqueta a la derecha.
class StyledCheckBox: public QWidget {
    Q_OBJECT

public:
    explicit StyledCheckBox(const QString& label, QWidget* parent = nullptr);

    bool isChecked() const { return checked_; }
    void setChecked(bool checked);

signals:
    void toggled(bool checked);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    bool checked_ = false;
    QString label_;
};

#endif  // STYLED_CONTROLS_H
