// src/main.cpp

#include "db/Database.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QFile>
#include <QMessageBox>

int main(int argc, char* argv[]) {

    QApplication app(argc, argv);
    app.setApplicationName("taskman");
    app.setOrganizationName("taskman");

    app.setWindowIcon(QIcon("resources/icon.png"));
    QFile qss("resources/style.qss");
    
    if (qss.open(QFile::ReadOnly | QFile::Text))
        app.setStyleSheet(QString::fromUtf8(qss.readAll()));

    if (!Database::init()) {
        QMessageBox::critical(nullptr, "taskman",
            "Failed to open the database.\nCheck ~/.local/share/taskman/ permissions.");
        return 1;
    }

    MainWindow w;
    w.show();
    return app.exec();
}