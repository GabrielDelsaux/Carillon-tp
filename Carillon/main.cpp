#include <QApplication>
#include "carillon.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    Carillon c;
    c.show();
    return app.exec();
}