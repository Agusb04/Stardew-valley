#ifndef PROTOCOL_TEST_H
#define PROTOCOL_TEST_H
#include <utility>

#include "common/networking/socket.h"
#include "common/protocolo/protocol.h"
#include "gtest/gtest.h"

TEST(ProtocolTest, RoundTrip) {
    Socket listener("34567");
    Socket client("127.0.0.1", "34567");
    Socket server = listener.accept();

    Protocol sender(std::move(client));
    Protocol receiver(std::move(server));

    sender.sendByte(0xAB);
    EXPECT_EQ(receiver.receiveByte(), 0xAB);

    sender.sendU16(0x1234);
    EXPECT_EQ(receiver.receiveU16(), 0x1234);

    sender.sendU32(0x12345678);
    EXPECT_EQ(receiver.receiveU32(), 0x12345678);

    sender.sendString("Prueba");
    EXPECT_EQ(receiver.receiveU16(), 6);
    EXPECT_EQ(receiver.receiveString(6), "Prueba");

    sender.sendString("");
    EXPECT_EQ(receiver.receiveU16(), 0);
    EXPECT_EQ(receiver.receiveString(0), "");
}

#endif
