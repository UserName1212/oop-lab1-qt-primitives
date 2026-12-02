#include "ui/MainWindow.h"

#include <QApplication>
#include <QDir>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("PrimitivesDiagramApp"));
    app.setOrganizationName(QStringLiteral("OOP_Lab"));

    const QString dbPath = QDir::current().filePath(QStringLiteral("primitives.db"));
    oop_lab::MainWindow window(dbPath);
    window.show();

    return app.exec();
}
