//
// Author  : Sylvain Deguire (VA2OPS)
// Date    : August 2026
// Purpose : QtScanner entry point — bare QApplication + MainWindow.
//

#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("QtScanner");
    app.setOrganizationName("LiaisonOS");

    MainWindow w;
    w.show();
    return app.exec();
}
