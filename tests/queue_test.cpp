#include "common/queue.h"

#include <atomic>
#include <chrono>
#include <future>
#include <thread>

#include "gtest/gtest.h"

namespace {

constexpr auto WAIT_TIMEOUT = std::chrono::milliseconds(500);
constexpr auto BLOCK_GRACE_PERIOD = std::chrono::milliseconds(50);

}  // namespace

TEST(QueueTest, CloseWakesBlockedProducer) {
    Queue<int> queue(1);
    queue.push(1);

    std::promise<void> finished;
    std::future<void> finishedFuture = finished.get_future();
    std::atomic<bool> caughtClosedQueue{false};

    std::thread producer([&queue, &finished, &caughtClosedQueue]() {
        try {
            queue.push(2);
        } catch (const ClosedQueue&) {
            caughtClosedQueue = true;
        }
        finished.set_value();
    });

    std::this_thread::sleep_for(BLOCK_GRACE_PERIOD);
    queue.close();

    EXPECT_EQ(finishedFuture.wait_for(WAIT_TIMEOUT), std::future_status::ready);
    EXPECT_TRUE(caughtClosedQueue.load());

    producer.join();
}

TEST(QueueTest, PushOnClosedQueueThrows) {
    Queue<int> queue(2);
    queue.close();

    EXPECT_THROW(queue.push(1), ClosedQueue);
}

TEST(QueueTest, PushOnFullClosedQueueThrows) {
    Queue<int> queue(1);
    queue.push(1);
    queue.close();

    EXPECT_THROW(queue.push(2), ClosedQueue);
}
