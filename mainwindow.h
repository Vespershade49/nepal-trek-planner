#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTabWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QTableWidget>
#include <QListWidget>
#include <QTextEdit>
#include <QLabel>
#include <vector>

#include "backend.h"
#include "Routeoptimizer.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onSearchSpots();
    void onFindTrek();
    void onCalculateBudget();
    void onFindRoute();
    void onShowEmergency();
    void onSaveItinerary();
    void onLoadItineraries();

private:
    // ── Core backend objects (your logic, untouched) ──────────
    Backend backend;
    RouteOptimizer routeOptimizer;

    QTabWidget *tabs;

    // ---- Tab 1: Explore Tourist Spots ----
    QComboBox      *categoryCombo;
    QLineEdit      *nameSearchEdit;
    QDoubleSpinBox *maxBudgetSpin;
    QPushButton    *searchSpotsBtn;
    QTableWidget   *spotsTable;

    // ---- Tab 2: Plan a Trek ----
    QComboBox      *fitnessCombo;
    QSpinBox       *daysSpin;
    QDoubleSpinBox *trekBudgetSpin;
    QPushButton    *findTrekBtn;
    QTableWidget   *treksTable;

    // ---- Tab 3: Budget Calculator ----
    QComboBox      *budgetTrekCombo;
    QListWidget    *budgetSpotsList;
    QSpinBox       *budgetDaysSpin;
    QComboBox      *accommodationCombo;
    QSpinBox       *numPeopleSpin;
    QPushButton    *calculateBudgetBtn;
    QTextEdit      *budgetResultText;
    QPushButton    *saveItineraryBtn;
    QPushButton    *loadItinerariesBtn;

    // ---- Tab 4: Route Optimizer (Dijkstra) ----
    QComboBox      *startCityCombo;
    QComboBox      *destCityCombo;
    QPushButton    *findRouteBtn;
    QTextEdit      *routeResultText;

    // ---- Tab 5: Emergency Info ----
    QComboBox      *regionCombo;
    QPushButton    *showEmergencyBtn;
    QTextEdit      *emergencyResultText;

    // Build each tab, return the finished page widget
    QWidget* setupSpotsTab();
    QWidget* setupTrekTab();
    QWidget* setupBudgetTab();
    QWidget* setupRouteTab();
    QWidget* setupEmergencyTab();

    // Helpers
    void populateSpotsTable(const std::vector<TouristSpot>& spots);
    void populateTreksTable(const std::vector<TrekRoute>& treks);
};

#endif // MAINWINDOW_H
