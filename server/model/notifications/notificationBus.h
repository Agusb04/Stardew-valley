#pragma once

#include <vector>

#include "common/notifications/Notification.h"

class NotificationBus {
public:
    void push(const Notification& notification);
    const std::vector<Notification>& getPending() const { return pending; }
    std::vector<Notification> takePending();

private:
    std::vector<Notification> pending;
};
