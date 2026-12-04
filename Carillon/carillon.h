//*********************************************************************************************
//* Programme : carillon.h                                                 Date : 27/11/2026
//*--------------------------------------------------------------------------------------------
//* Dernière mise à jour : 27/11/2026
//*
//* Programmeurs : Gabriel Delsaux                                            Classe : CIEL2
//*                Loic Delobel
//*--------------------------------------------------------------------------------------------
//* But : Déclarer la classe Carillon et les membres nécessaires au pilotage des carillons
//* Programmes associés : carillon.cpp, main.cpp
//*********************************************************************************************

#pragma once

#include <QWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QTcpSocket>
#include <QElapsedTimer>
#include <QVector>
#include <QPair>

class QKeyEvent;
class QCloseEvent;

//Déclarer la classe

class Carillon : public QWidget
{
public:
    Carillon();

protected:
    void keyPressEvent(QKeyEvent* e) override;
    void closeEvent(QCloseEvent* e) override;

private:
    void ecrire();
    bool frapper(int i);
    void toutCouper();

    //Ajout de la connexion TCP
    QTcpSocket sock;

    //Ajout des boutons 
    QLineEdit* ip = new QLineEdit("192.168.64.125");
    QPushButton* btnCo = new QPushButton("Connexion");
    QPushButton* btnEnreg = new QPushButton("Enregistrer");
    QPushButton* btnLire = new QPushButton("Lire");
    QPushButton* btnStop = new QPushButton("TOUT COUPER");
    QPushButton* cloche[4];

    const int touches[4] = { Qt::Key_Q, Qt::Key_S, Qt::Key_D, Qt::Key_F };

    //enregistrement sur 16 bits
    quint16 masque = 0; 
    //Compte les trames envoyé
    quint16 trame = 0;   
    //Anti rebond
    QElapsedTimer dernier[4], chrono;
    //Liste les notes enregistrer
    QVector<QPair<qint64, int>> notes;  
    bool enreg = false;
    int lecture = 0;   
};