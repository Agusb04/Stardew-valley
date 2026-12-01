#include <cstdint>
#include <stdexcept>
#include <string>

#include "gtest/gtest.h"
#include "tests/support/WirePair.h"

// Primitivas del protocolo base (byte, u16, u32 y string con prefijo).
TEST(ProtocolTest, RoundTrip) {
    auto pair = test_support::WirePair::make();

    pair.server.sendByte(0xAB);
    EXPECT_EQ(pair.client.receiveByte(), 0xAB);

    pair.server.sendU16(0x1234);
    EXPECT_EQ(pair.client.receiveU16(), 0x1234);

    pair.server.sendU32(0x12345678);
    EXPECT_EQ(pair.client.receiveU32(), 0x12345678);

    pair.server.sendString("Prueba");
    EXPECT_EQ(pair.client.receiveU16(), 6);
    EXPECT_EQ(pair.client.receiveString(6), "Prueba");

    pair.server.sendString("");
    EXPECT_EQ(pair.client.receiveU16(), 0);
    EXPECT_EQ(pair.client.receiveString(0), "");
}

TEST(ProtocolTest, SendStringRejectsStringsThatDoNotFitTheU16Length) {
    auto pair = test_support::WirePair::make();

    const std::string tooLong(static_cast<std::size_t>(UINT16_MAX) + 1, 'x');
    EXPECT_THROW(pair.server.sendString(tooLong), std::length_error);

    // No se envió nada del string rechazado: el stream sigue sincronizado.
    const std::string maxSized(UINT16_MAX, 'y');
    pair.server.sendString(maxSized);
    EXPECT_EQ(pair.client.receiveU16(), UINT16_MAX);
    EXPECT_EQ(pair.client.receiveString(UINT16_MAX), maxSized);
}
