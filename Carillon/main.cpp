//*********************************************************************************************
//* Programme : main.cpp                                                 Date : 27/11/2026
//*--------------------------------------------------------------------------------------------
//* Dernière mise à jour : 27/11/2026
//*
//* Programmeurs : Gabriel Delsaux                                            Classe : CIEL2
//*                Loic Delobel
//*--------------------------------------------------------------------------------------------
//* But : Initialiser l'application Qt et afficher la fenêtre principale Carillon
//* Programmes associés : carillon.h, carillon.cpp
//*********************************************************************************************

#include <QApplication>
#include "carillon.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    //le constructeurs s'éxécute ici
    Carillon c;
    c.show();
    return app.exec();
}