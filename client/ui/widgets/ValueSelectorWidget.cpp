#include "ValueSelectorWidget.h"

#include <algorithm>
#include <numeric>
#include <vector>

#include "ui/widgets/UiTheme.h"

namespace {

CycleControl::Formatter oneBasedFormatter() {
    return [](int index) { return QString::number(index + 1); };
}

int normalizedIndex(int value, int count) { return value >= 0 && value < count ? value : 0; }

}  // namespace

ValueSelectorWidget::ValueSelectorWidget(const QString& title, int totalOptions, int initialValue,
                                         QWidget* parent):
        CycleControl(title, totalOptions, normalizedIndex(initialValue, totalOptions),
                     oneBasedFormatter(), parent) {
    values.resize(totalOptions > 0 ? totalOptions : 1);
    std::iota(values.begin(), values.end(), 0);
    applyStyle();
    connectChanges();
}

ValueSelectorWidget::ValueSelectorWidget(const QString& title, const std::vector<int>& validValues,
                                         int initialIndex, QWidget* parent):
        CycleControl(title, static_cast<int>(validValues.size()),
                     normalizedIndex(initialIndex, static_cast<int>(validValues.size())),
                     oneBasedFormatter(), parent),
        values(validValues) {
    if (values.empty()) {
        values.push_back(0);
    }
    applyStyle();
    connectChanges();
}

void ValueSelectorWidget::applyStyle() {
    setArrowStyle(UiTheme::arrowButtonStyle(14, QStringLiteral("white"), "4px 10px"));
    configureTitle(15, 110);
    setTitleTooltip(true);
    configureValue(16, 64, true, true);
    setSpacing(6);
}

int ValueSelectorWidget::currentValue() const {
    if (values.empty()) {
        return 0;
    }
    return values[static_cast<std::size_t>(currentIndex())];
}

void ValueSelectorWidget::setValue(int value) {
    const auto it = std::find(values.begin(), values.end(), value);
    if (it != values.end()) {
        setCurrentIndex(static_cast<int>(it - values.begin()));
    }
}

void ValueSelectorWidget::onIndexChanged(int) { emit valueChanged(currentValue()); }

void ValueSelectorWidget::connectChanges() {
    connect(this, &CycleControl::indexChanged, this, &ValueSelectorWidget::onIndexChanged);
}
