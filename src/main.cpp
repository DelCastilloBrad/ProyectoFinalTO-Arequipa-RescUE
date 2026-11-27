#include "application/Verification.h"
#include "infrastructure/SqliteRepository.h"
#include "presentation/MainWindow.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QFile>
#include <QMessageBox>
#include <QStandardPaths>
#include <QTimer>
#include <cstdio>
int main(int argc, char **argv) {
    bool verification = false;
    for (int i = 1; i < argc; ++i)
        if (QString::fromLocal8Bit(argv[i]) == "--verify")
            verification = true;
    if (verification) {
        QCoreApplication app(argc, argv);
        try {
            return are::verify();
        } catch (const std::exception &e) {
            std::fprintf(stderr, "Error de verificación: %s\n", e.what());
            return 1;
        }
    }
    QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("UNSA");
    QCoreApplication::setApplicationName("ARE-Nativo-Lab10");
    QCommandLineParser parser;
    parser.setApplicationDescription("ARE · Simulador académico C++17 y Qt Widgets");
    parser.addHelpOption();
    parser.addOption(
        {"database", "Archivo SQLite nativo separado (se crea con datos demo si no existe).", "archivo"});
    parser.addOption({"capture", "Guardar las diez vistas y cerrar (revisión de interfaz).", "directorio"});
    parser.addOption(
        {"ui-verify", "Verificar el flujo visible sobre una base nueva y guardar evidencias.", "directorio"});
    parser.process(app);
    try {
        QString path = parser.value("database");
        if (path.isEmpty())
            path =
                QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/are-native.sqlite";
        are::SqliteRepository repository(path);
        are::Service service(repository);
        are::Controller controller(service);
        QFile style(":/style.qss");
        if (style.open(QIODevice::ReadOnly))
            app.setStyleSheet(QString::fromUtf8(style.readAll()));
        are::MainWindow window(controller, repository.path());
        window.show();
        if (parser.isSet("capture"))
            QTimer::singleShot(600, [&] {
                window.capturePages(parser.value("capture"));
                app.quit();
            });
        if (parser.isSet("ui-verify"))
            QTimer::singleShot(200, [&] {
                try {
                    window.verifyUi(parser.value("ui-verify"));
                    app.exit(0);
                } catch (const std::exception &e) {
                    std::fprintf(stderr, "UI FAIL: %s\n", e.what());
                    app.exit(1);
                }
            });
        return app.exec();
    } catch (const std::exception &e) {
        QMessageBox::critical(nullptr, "ARE · No se pudo iniciar", QString::fromUtf8(e.what()));
        return 1;
    }
}
