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
#include <QDateEdit>
#include <vector>

#include "backend.h"
#include "Routeoptimizer.h"
#include "mysqlmanager.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(int userId = 0, QString userName = "Guest", QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onSearchSpots();
    void onFindTrek();
    void onCalculateBudget();
    void onFindRoute();
    void onShowEmergency();
    void onSaveItinerary();
    void onLoadItineraries();
    void onCreateBooking();
    void onRefreshBookings();
    void onConfirmBooking();
    void onCancelBooking();
    void onAssignGuide();
    void onLoadReviews();
    void onSubmitReview();

private:
    // ── Logged-in user (from LoginDialog) ──────────────────────
    int     currentUserId;
    QString currentUserName;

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

    // Remembers the last calculated budget so the Save button can
    // build a real Itinerary + Transaction records (matches ER diagram)
    bool                 hasCalculatedBudget = false;
    TrekRoute            lastSelectedTrek;
    std::vector<TouristSpot> lastSelectedSpots;
    double               lastTotalCost = 0;

    // ---- Tab 4: Route Optimizer (Dijkstra) ----
    QComboBox      *startCityCombo;
    QComboBox      *destCityCombo;
    QPushButton    *findRouteBtn;
    QTextEdit      *routeResultText;

    // ---- Tab 5: Emergency Info ----
    QComboBox      *regionCombo;
    QPushButton    *showEmergencyBtn;
    QTextEdit      *emergencyResultText;

    // ---- Tab 6: Bookings (MySQL - Users/Guides/Bookings/Permits/Reviews) ----
    MySqlManager   mysqlManager;

    QComboBox      *bookingUserCombo;
    QComboBox      *bookingTrekCombo;
    QDateEdit      *bookingDateEdit;
    QSpinBox       *bookingPeopleSpin;
    QPushButton    *createBookingBtn;
    QLabel         *bookingResultLabel;

    QTableWidget   *bookingsTable;
    QPushButton    *refreshBookingsBtn;
    QPushButton    *confirmBookingBtn;
    QPushButton    *cancelBookingBtn;
    QComboBox      *assignGuideCombo;
    QPushButton    *assignGuideBtn;

    QTableWidget   *guidesTable;

    QComboBox      *reviewsTrekCombo;
    QPushButton    *loadReviewsBtn;
    QTableWidget   *reviewsTable;
    QComboBox      *reviewUserCombo;
    QSpinBox       *reviewRatingSpin;
    QLineEdit      *reviewCommentEdit;
    QPushButton    *submitReviewBtn;

    // Build each tab, return the finished page widget
    QWidget* setupSpotsTab();
    QWidget* setupTrekTab();
    QWidget* setupBudgetTab();
    QWidget* setupRouteTab();
    QWidget* setupEmergencyTab();
    QWidget* setupBookingsTab();

    // Helpers
    void populateSpotsTable(const std::vector<TouristSpot>& spots);
    void populateTreksTable(const std::vector<TrekRoute>& treks);
    void populateBookingsTable(const std::vector<BookingDetail>& bookings);
    void populateGuidesTable(const std::vector<Guide>& guides);
    void populateReviewsTable(const std::vector<Review>& reviews);
    void styleTable(QTableWidget *table); // adds padding/spacing so tables don't look cramped
};

#endif // MAINWINDOW_H