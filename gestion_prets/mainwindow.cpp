#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QFileDialog>
#include <QJsonDocument>
#include <QJsonArray>
#include <QFile>
#include <QMessageBox>
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QTextEdit>
#include <QStandardPaths>
#include <QDebug>
#include <QDialogButtonBox>

// --- Implémentation de la structure Livre ---

QJsonObject Livre::toJson() const {
    QJsonObject obj;
    obj["isbn"] = isbn;
    obj["titre"] = titre;
    obj["auteur"] = auteur;
    obj["editeur"] = editeur;
    obj["date_publication"] = datePublication;
    obj["pages"] = pages;
    obj["description"] = description;
    obj["est_emprunte"] = estEmprunte; // Sauvegarde du statut
    return obj;
}

Livre Livre::fromJson(const QJsonObject &obj) {
    Livre l;
    l.isbn = obj["isbn"].toString();
    l.titre = obj["titre"].toString();
    l.auteur = obj["auteur"].toString();
    l.editeur = obj["editeur"].toString();
    l.datePublication = obj["date_publication"].toString();
    l.pages = obj["pages"].toInt();
    l.description = obj["description"].toString();
    // Par défaut false si le champ n'existe pas (cas de l'import initial)
    l.estEmprunte = obj["est_emprunte"].toBool(false); 
    return l;
}

// --- Implémentation de MainWindow ---

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    // Définition du chemin de la BDD locale (dans le dossier de l'exécutable ou Documents)
    cheminBdd = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/bibliclos/biblio_bdd.json";

    setupUi();
    chargerBdd(); // Charge la BDD existante au démarrage
}

MainWindow::~MainWindow()
{
}

void MainWindow::setupUi() {
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    // Configuration du tableau
    tableLivres = new QTableWidget(this);
    tableLivres->setColumnCount(5);
    tableLivres->setHorizontalHeaderLabels({"ISBN", "Titre", "Auteur", "Éditeur", "Statut"});
    tableLivres->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch); // Titre extensible
    tableLivres->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableLivres->setEditTriggers(QAbstractItemView::NoEditTriggers); // Lecture seule

    // Boutons
    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnImport = new QPushButton("Importer JSON (Source)", this);
    btnAjout = new QPushButton("Ajouter un livre", this);
    btnPret = new QPushButton("Emprunter / Rendre", this);

    btnLayout->addWidget(btnImport);
    btnLayout->addWidget(btnAjout);
    btnLayout->addWidget(btnPret);

    mainLayout->addWidget(tableLivres);
    mainLayout->addLayout(btnLayout);

    setWindowTitle("Gestionnaire de Bibliothèque - Bibliclos");
    resize(800, 600);

    // Connexions
    connect(btnImport, &QPushButton::clicked, this, &MainWindow::importerJson);
    connect(btnAjout, &QPushButton::clicked, this, &MainWindow::ajouterLivreManuel);
    connect(btnPret, &QPushButton::clicked, this, &MainWindow::basculerStatutPret);
}

void MainWindow::rafraichirTable() {
    tableLivres->setRowCount(0);
    for (int i = 0; i < listeLivres.size(); ++i) {
        const Livre &l = listeLivres[i];
        tableLivres->insertRow(i);

        tableLivres->setItem(i, 0, new QTableWidgetItem(l.isbn));
        tableLivres->setItem(i, 1, new QTableWidgetItem(l.titre));
        tableLivres->setItem(i, 2, new QTableWidgetItem(l.auteur));
        tableLivres->setItem(i, 3, new QTableWidgetItem(l.editeur));
        
        QTableWidgetItem *itemStatut = new QTableWidgetItem(l.estEmprunte ? "EMPRUNTÉ" : "EN STOCK");
        if (l.estEmprunte) {
            itemStatut->setBackground(Qt::red);
            itemStatut->setForeground(Qt::white);
        } else {
            itemStatut->setBackground(Qt::green);
            itemStatut->setForeground(Qt::black);
        }
        tableLivres->setItem(i, 4, itemStatut);
    }
}

void MainWindow::chargerBdd() {
    QFile file(cheminBdd);
    if (!file.open(QIODevice::ReadOnly)) {
        // Pas de BDD, on démarre à vide
        return;
    }

    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    QJsonArray array = doc.array();

    listeLivres.clear();
    for (const QJsonValue &val : array) {
        listeLivres.append(Livre::fromJson(val.toObject()));
    }
    file.close();
    rafraichirTable();
}

void MainWindow::sauvegarderBdd() {
    QJsonArray array;
    for (const Livre &l : listeLivres) {
        array.append(l.toJson());
    }

    QJsonDocument doc(array);
    QFile file(cheminBdd);
    
    // Assurer que le dossier existe
    QFileInfo fileInfo(cheminBdd);
    QDir dir = fileInfo.dir();
    if (!dir.exists()) dir.mkpath(".");

    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson());
        file.close();
    } else {
        QMessageBox::warning(this, "Erreur", "Impossible de sauvegarder la base de données.");
    }
}

void MainWindow::importerJson() {
    QString chemin = QFileDialog::getOpenFileName(this, "Ouvrir fichier JSON", 
                                                  QDir::homePath(), "Fichiers JSON (*.json)");
    if (!chemin.isEmpty()) {
        traiterFichierJson(chemin);
    }
}

void MainWindow::traiterFichierJson(const QString &chemin) {
    QFile file(chemin);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Erreur", "Impossible d'ouvrir le fichier.");
        return;
    }

    QByteArray data = file.readAll();
    QJsonDocument doc = QJsonDocument::fromJson(data);
    
    if (!doc.isArray()) {
        QMessageBox::warning(this, "Erreur", "Le format JSON doit être un tableau.");
        return;
    }

    QJsonArray array = doc.array();
    int ajoutCompteur = 0;

    for (const QJsonValue &val : array) {
        Livre nouveauLivre = Livre::fromJson(val.toObject());
        // Optionnel : Vérifier les doublons par ISBN ici si nécessaire
        listeLivres.append(nouveauLivre);
        ajoutCompteur++;
    }

    file.close();
    sauvegarderBdd(); // Mise à jour de la BDD locale
    rafraichirTable();
    QMessageBox::information(this, "Succès", QString("%1 livres importés.").arg(ajoutCompteur));
}

void MainWindow::ajouterLivreManuel() {
    QDialog dlg(this);
    dlg.setWindowTitle("Ajouter un livre");
    QFormLayout *layout = new QFormLayout(&dlg);

    QLineEdit *editIsbn = new QLineEdit(&dlg);
    QLineEdit *editTitre = new QLineEdit(&dlg);
    QLineEdit *editAuteur = new QLineEdit(&dlg);
    QLineEdit *editEditeur = new QLineEdit(&dlg);
    QSpinBox *spinPages = new QSpinBox(&dlg);
    spinPages->setRange(0, 10000);
    
    layout->addRow("ISBN:", editIsbn);
    layout->addRow("Titre:", editTitre);
    layout->addRow("Auteur:", editAuteur);
    layout->addRow("Éditeur:", editEditeur);
    layout->addRow("Pages:", spinPages);

    QDialogButtonBox *btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    layout->addRow(btnBox);

    connect(btnBox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btnBox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() == QDialog::Accepted) {
        Livre l;
        l.isbn = editIsbn->text();
        l.titre = editTitre->text();
        l.auteur = editAuteur->text();
        l.editeur = editEditeur->text();
        l.pages = spinPages->value();
        l.estEmprunte = false;
        // Date et description vides pour l'ajout rapide manuel
        
        listeLivres.append(l);
        sauvegarderBdd();
        rafraichirTable();
    }
}

void MainWindow::basculerStatutPret() {
    int row = tableLivres->currentRow();
    if (row < 0 || row >= listeLivres.size()) {
        QMessageBox::warning(this, "Attention", "Veuillez sélectionner un livre.");
        return;
    }

    // Bascule le booléen
    listeLivres[row].estEmprunte = !listeLivres[row].estEmprunte;
    
    sauvegarderBdd();
    rafraichirTable();
}