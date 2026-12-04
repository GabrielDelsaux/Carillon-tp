//*********************************************************************************************
//* Programme : carillon.cpp                                               Date : 27/11/2026
//*--------------------------------------------------------------------------------------------
//* Dernière mise à jour : 27/11/2026
//*
//* Programmeurs : Gabriel Delsaux                                            Classe : CIEL2
//*                Loic Delobel
//*--------------------------------------------------------------------------------------------
//* But : Implémenter l'interface Qt, la communication Modbus TCP et le pilotage des cloches
//* Programmes associés : carillon.h, main.cpp
//*********************************************************************************************

#include "carillon.h"

#include <QVBoxLayout>
#include <QTimer>
#include <QKeyEvent>
#include <QCloseEvent>

Carillon::Carillon()
{
    setWindowTitle("Carillon");
    //page verticale
    QVBoxLayout* l = new QVBoxLayout(this);
    //ajout champ ip et bouton connexion
    l->addWidget(ip);
    l->addWidget(btnCo);

    const char* noms[4] = { "Grosse [Q]", "Moyenne [S]", "Intermediaire [D]", "Petite [F]" };
    for (int i = 0; i < 4; ++i) {
        cloche[i] = new QPushButton(noms[i]);
        //interdit de prendre le focus
        cloche[i]->setFocusPolicy(Qt::NoFocus);
        l->addWidget(cloche[i]);
        //relie le signal pressed pour envoyé a frapper
        connect(cloche[i], &QPushButton::pressed, this, [=]() { frapper(i); });
    }

    //Ajout des 3 derniers boutons 
    l->addWidget(btnEnreg);
    l->addWidget(btnLire);
    l->addWidget(btnStop);

    //Permet de ne pas faire de focus pour que les touches fonctionnent 
    for (auto b : { btnCo, btnEnreg, btnLire, btnStop }) b->setFocusPolicy(Qt::NoFocus);

    connect(btnCo, &QPushButton::clicked, this, [=]() {
        if (sock.state() == QAbstractSocket::ConnectedState) {
            //Permet de couper toutres les cloches
            toutCouper();
            sock.disconnectFromHost();
        }
        else sock.connectToHost(ip->text().trimmed(), 502);
        });
    //signal émis quand la connexion TCp est établie
    connect(&sock, &QTcpSocket::connected, this, [=]() {
        btnCo->setText("Deconnexion");
        toutCouper();   
        setFocus();
        });
    //Signal émis quand la connexion se ferme 
    connect(&sock, &QTcpSocket::disconnected, this, [=]() {
        btnCo->setText("Connexion");
        lecture++;
        });

    // un seul bouton pour demarrer et arreter l'enregistrement
    connect(btnEnreg, &QPushButton::clicked, this, [=]() {
        enreg = !enreg;
        if (enreg) notes.clear();
        btnEnreg->setText(enreg ? "Arreter l'enregistrement" : "Enregistrer");
        });
    //Permet d'arreter l'enregistrement si on lit alors qu'on enregistre dèja 
    connect(btnLire, &QPushButton::clicked, this, [=]() {
        enreg = false;
        btnEnreg->setText("Enregistrer");
        //ajout de l'id du numéro de lecture 
        const int id = ++lecture;
        for (auto n : notes)
            //Ajoute une minuterie pour chaque note
            QTimer::singleShot(int(n.first), this, [=]() {
            if (id == lecture) frapper(n.second);
                });
        });

    connect(btnStop, &QPushButton::clicked, this, [=]() { toutCouper(); });
}

//Créer un tableau de 12 octets tous à 0 
void Carillon::ecrire()
{
    QByteArray f(12, 0);
    //Envoie de 16 bits 
    f[0] = char(trame >> 8);  f[1] = char(trame & 0xFF);
    //Octet 5 vaut 6 
    f[5] = 6;
    //permet d'écrire un enregistrement 
    f[7] = 6;    
    //Permet de stocker dans MW2 donc la case mémoire numéro 2 de l'automate
    f[9] = 2;    
    //masque de bits sur 2 octets 
    f[10] = char(masque >> 8); f[11] = char(masque & 0xFF);
    trame++;
    //Envoie de tout les octets sur le réseau 
    sock.write(f);
}

bool Carillon::frapper(int i)
{
    if (sock.state() != QAbstractSocket::ConnectedState) return false;

    //anti rebond 
    if (dernier[i].isValid() && dernier[i].elapsed() < 250) return false;
    dernier[i].restart();

    //Décale le bit 1 
    masque |= 1 << i;  ecrire();
    
    //au bout de 60ms le marteur se remet en position
    QTimer::singleShot(60, this, [=]() { masque &= ~(1 << i); ecrire(); });

    //permet ol'enregistrement
    if (enreg) {
        if (notes.isEmpty()) chrono.start();   
        notes.append({ chrono.elapsed(), i });
    }
    return true;
}

void Carillon::toutCouper()
{
    lecture++;   // annule la lecture en cours
    masque = 0;
    if (sock.state() == QAbstractSocket::ConnectedState) ecrire();
}

void Carillon::keyPressEvent(QKeyEvent* e)
{
    //Si on maintiens une touche c'est ignoré 
    if (e->isAutoRepeat()) return;   
    //Compare les touches pour savoir quelle cloche doit sonné
    for (int i = 0; i < 4; ++i)
        if (e->key() == touches[i]) frapper(i);
}

void Carillon::closeEvent(QCloseEvent*)
{
    toutCouper();
    sock.disconnectFromHost();
}