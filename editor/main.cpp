#include <QApplication>
#include <QString>

#include "editor/view/MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    MainWindow window;
    // Si se pasa un archivo como argumento, se abre directamente: taller_editor mundo.toml
    if (argc > 1) {
        window.openMap(QString::fromLocal8Bit(argv[1]));
    }
    window.show();
    return app.exec();
}
