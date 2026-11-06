#ifndef NOTIFICATION_MESSAGE_H
#define NOTIFICATION_MESSAGE_H

#include <utility>
#include <vector>

#include "OutGoingMessages.h"
#include "common/notifications/Notification.h"

class NotificationMessage final: public OutGoingMessage {
private:
    std::vector<Notification> notifications;

public:
    explicit NotificationMessage(std::vector<Notification> notifications):
            notifications(std::move(notifications)) {}

    void send(ServerProtocol& protocol) const override {
        protocol.sendNotifications(notifications);
    }
};

#endif  // NOTIFICATION_MESSAGE_H
