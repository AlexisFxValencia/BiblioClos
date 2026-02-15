#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableWidget>
#include <QPushButton>
#include <QVector>
#include <QJsonObject>

// Structure représentant un livre
struct Livre {
    QString isbn;
    QString titre;
    QString auteur;
    QString editeur;
    QString datePublication;
    int pages;
    QString description;
    bool estEmprunte; // Champ pour gérer le prêt

    // Sérialisation JSON
    QJsonObject toJson() const;
    static Livre fromJson(const QJsonObject &obj);
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Actions des boutons
    void importerJson();
    void ajouterLivreManuel();
    void basculerStatutPret();

private:
    // UI Elements
    QTableWidget *tableLivres;
    QPushButton *btnImport;
    QPushButton *btnAjout;
    QPushButton *btnPret;

    // Données
    QVector<Livre> listeLivres;
    QString cheminBdd; // Chemin vers le fichier de sauvegarde (biblio_bdd.json)

    // Méthodes internes
    void setupUi();
    void rafraichirTable();
    
    // Gestion de la BDD
    void chargerBdd();
    void sauvegarderBdd();
    
    // Helper pour l'import
    void traiterFichierJson(const QString &chemin);
};

#endif // MAINWINDOW_H