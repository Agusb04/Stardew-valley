#include "UiToast.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QTimer>
#include <Qt>

#include "UiTheme.h"

namespace {

// Mensajes de cultivo/animal: arriba a la izquierda, hasta 5 apilados.
constexpr int MESSAGE_X = 12;
constexpr int MESSAGE_Y = 12;
constexpr int MESSAGE_STEP = 34;
constexpr int MESSAGE_SLOTS = 5;
constexpr int MESSAGE_WIDTH = 240;
constexpr int MESSAGE_DURATION_MS = 3500;

// Resultados de regalo: columna derecha, debajo del reloj.
constexpr int RESULT_RIGHT_MARGIN = 20;
constexpr int RESULT_Y = 320;
constexpr int RESULT_STEP = 76;
constexpr int RESULT_SLOTS = 4;
constexpr int RESULT_WIDTH = 290;
constexpr int RESULT_HEIGHT = 64;
constexpr int RESULT_DURATION_MS = 4000;

}  // namespace

void UiToast::showMessage(QWidget* parent, const QString& text, int sequence) {
    auto* toast = new QLabel(text, parent);
    toast->setStyleSheet(UiTheme::messageToastStyle());
    toast->setFixedWidth(MESSAGE_WIDTH);
    // El reloj ocupa la esquina derecha; apilar acá a la izquierda no tapa el HUD.
    toast->move(MESSAGE_X, MESSAGE_Y + (sequence % MESSAGE_SLOTS) * MESSAGE_STEP);
    toast->show();
    QTimer::singleShot(MESSAGE_DURATION_MS, toast, &QObject::deleteLater);
}

void UiToast::showResult(QWidget* parent, const QString& title, const QString& detail,
                         const QString& accent, const QPixmap& icon, int sequence) {
    auto* toast = new QWidget(parent);
    toast->setAttribute(Qt::WA_StyledBackground, true);
    toast->setStyleSheet(UiTheme::resultToastStyle(accent));
    auto* row = new QHBoxLayout(toast);
    row->setContentsMargins(10, 8, 10, 8);
    row->setSpacing(10);

    auto* iconLabel = new QLabel(toast);
    iconLabel->setPixmap(icon.scaled(32, 32, Qt::KeepAspectRatio, Qt::FastTransformation));
    row->addWidget(iconLabel);

    auto* text = new QLabel(toast);
    text->setText(QString("<b style='color:%1;'>%2</b><br><span style='color:%3;'>%4</span>")
                          .arg(accent, title, QString::fromLatin1(UiTheme::GIFT_TEXT), detail));
    text->setWordWrap(true);
    row->addWidget(text, 1);

    toast->setFixedSize(RESULT_WIDTH, RESULT_HEIGHT);
    toast->move(parent->width() - RESULT_WIDTH - RESULT_RIGHT_MARGIN,
                RESULT_Y + (sequence % RESULT_SLOTS) * RESULT_STEP);
    toast->show();
    // Se eleva explícitamente para que ningún widget del reloj lo tape.
    toast->raise();
    QTimer::singleShot(RESULT_DURATION_MS, toast, &QObject::deleteLater);
}
