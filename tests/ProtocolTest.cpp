#ifndef PROTOCOL_TEST_H
#define PROTOCOL_TEST_H
#include <cstdint>
#include <stdexcept>
#include <string>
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

TEST(ProtocolTest, SendStringRejectsStringsThatDoNotFitTheU16Length) {
    Socket listener("34574");
    Socket client("127.0.0.1", "34574");
    Socket server = listener.accept();

    Protocol sender(std::move(client));
    Protocol receiver(std::move(server));

    const std::string tooLong(static_cast<std::size_t>(UINT16_MAX) + 1, 'x');
    EXPECT_THROW(sender.sendString(tooLong), std::length_error);

    // No se envió nada del string rechazado: el stream sigue sincronizado.
    const std::string maxSized(UINT16_MAX, 'y');
    sender.sendString(maxSized);
    EXPECT_EQ(receiver.receiveU16(), UINT16_MAX);
    EXPECT_EQ(receiver.receiveString(UINT16_MAX), maxSized);
}

#endif
