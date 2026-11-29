#ifndef CHAT_OVERLAY_H
#define CHAT_OVERLAY_H

#include <QLineEdit>
#include <QPixmap>
#include <QTextEdit>

#include "common/messages/ChatDTO.h"
#include "ui/game/overlays/GamePopup.h"

class QToolButton;

// Chat flotante: muestra broadcast/privado y permite escribir comandos.
class ChatOverlay: public GamePopup {
    Q_OBJECT
public:
    explicit ChatOverlay(QWidget* parent = nullptr);
    void append(const ChatDTO& chat);
    void focusInput();

signals:
    void messageSubmitted(const QString& text);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QTextEdit* history = nullptr;
    QLineEdit* input = nullptr;
    QToolButton* quickButton = nullptr;
    QToolButton* privateButton = nullptr;
    QToolButton* broadcastButton = nullptr;
    QToolButton* helpButton = nullptr;
    QPixmap chatBackground;
};

#endif  // CHAT_OVERLAY_H
