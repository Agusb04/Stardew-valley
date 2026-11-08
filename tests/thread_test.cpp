#include "common/thread.h"

#include <stdexcept>

#include "gtest/gtest.h"

namespace {

class NoOpThread final: public Thread {
public:
    void run() override {}
};

}  // namespace

TEST(ThreadTest, StartTwiceThrows) {
    NoOpThread thread;
    thread.start();

    EXPECT_THROW(thread.start(), std::runtime_error);

    thread.stop();
    thread.join();
}

TEST(ThreadTest, JoinWithoutStartIsSafe) {
    NoOpThread thread;

    EXPECT_NO_THROW(thread.join());
}
