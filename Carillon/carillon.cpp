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
    QVBoxLayout* l = new QVBoxLayout(this);
    l->addWidget(ip);
    l->addWidget(btnCo);

    const char* noms[4] = { "Grosse [Q]", "Moyenne [S]", "Intermediaire [D]", "Petite [F]" };
    for (int i = 0; i < 4; ++i) {
        cloche[i] = new QPushButton(noms[i]);
        cloche[i]->setFocusPolicy(Qt::NoFocus);
        l->addWidget(cloche[i]);
        connect(cloche[i], &QPushButton::pressed, this, [=]() { frapper(i); });
    }
    l->addWidget(btnEnreg);
    l->addWidget(btnLire);
    l->addWidget(btnStop);

    // sans ca les boutons gardent le focus et les touches Q S D F ne marchent plus
    for (auto b : { btnCo, btnEnreg, btnLire, btnStop }) b->setFocusPolicy(Qt::NoFocus);

    connect(btnCo, &QPushButton::clicked, this, [=]() {
        if (sock.state() == QAbstractSocket::ConnectedState) {
            toutCouper();
            sock.disconnectFromHost();
        }
        else sock.connectToHost(ip->text().trimmed(), 502);
        });
    connect(&sock, &QTcpSocket::connected, this, [=]() {
        btnCo->setText("Deconnexion");
        toutCouper();   // par securite, on part de zero
        setFocus();
        });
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

    connect(btnLire, &QPushButton::clicked, this, [=]() {
        enreg = false;
        btnEnreg->setText("Enregistrer");
        const int id = ++lecture;
        // un timer par note, plus simple qu'une boucle avec index
        for (auto n : notes)
            QTimer::singleShot(int(n.first), this, [=]() {
            if (id == lecture) frapper(n.second);
                });
        });

    connect(btnStop, &QPushButton::clicked, this, [=]() { toutCouper(); });
}

// trame Modbus "ecrire un registre" (fonction 6), on envoie masque dans MW2
void Carillon::ecrire()
{
    QByteArray f(12, 0);
    f[0] = char(trame >> 8);  f[1] = char(trame & 0xFF);
    f[5] = 6;    // longueur
    f[7] = 6;    // fonction 06
    f[9] = 2;    // adresse = MW2
    f[10] = char(masque >> 8); f[11] = char(masque & 0xFF);
    trame++;
    sock.write(f);
}

bool Carillon::frapper(int i)
{
    if (sock.state() != QAbstractSocket::ConnectedState) return false;

    // pas deux coups trop rapproches sur la meme cloche, sinon on abime le marteau
    if (dernier[i].isValid() && dernier[i].elapsed() < 250) return false;
    dernier[i].restart();

    masque |= 1 << i;  ecrire();
    // on relache apres 60 ms pour que le marteau retombe
    QTimer::singleShot(60, this, [=]() { masque &= ~(1 << i); ecrire(); });

    if (enreg) {
        if (notes.isEmpty()) chrono.start();   // le temps part de la 1ere note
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
    if (e->isAutoRepeat()) return;   // touche maintenue = on ignore
    for (int i = 0; i < 4; ++i)
        if (e->key() == touches[i]) frapper(i);
}

void Carillon::closeEvent(QCloseEvent*)
{
    toutCouper();
    sock.disconnectFromHost();
}