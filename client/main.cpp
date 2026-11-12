#include <QApplication>
#include <QMessageBox>
#include <exception>
#include <iostream>
#include <memory>

#include "client/network/ServerConnection.h"
#include "ui/screens/MainWindow.h"

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <host> <port>\n";
        return 1;
    }

    QApplication app(argc, argv);

    std::unique_ptr<ServerConnection> connection;
    try {
        connection = std::make_unique<ServerConnection>(argv[1], argv[2]);
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Stardew Valley",
                              QString("No se pudo conectar al servidor: %1").arg(error.what()));
        return 1;
    }

    MainWindow window(*connection);
    window.show();

    return app.exec();
}
