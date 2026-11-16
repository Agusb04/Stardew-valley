#include "server/model/notifications/notificationBus.h"

#include <vector>
void NotificationBus::push(const Notification& notification) { pending.push_back(notification); }

std::vector<Notification> NotificationBus::takePending() {
    std::vector<Notification> notifications;
    notifications.swap(pending);
    return notifications;
}
