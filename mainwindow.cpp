#include "mainwindow.h"
#include "data.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QStringList>
#include <QDateTime>
#include <QGroupBox>
#include <QScrollArea>
#include <QDialog>

MainWindow::MainWindow(int userId, QString userName, QWidget *parent)
    : QMainWindow(parent), currentUserId(userId), currentUserName(userName)
{
    setWindowTitle("Nepal Tourism & Trek Planner - Logged in as " + currentUserName);
    resize(1200, 800);

    // Load all tourist spots, trek routes, and emergency info into the backend
    loadAllData(backend);
    // routeOptimizer already builds its graph in its own constructor

    tabs = new QTabWidget(this);
    tabs->addTab(setupSpotsTab(),     "Explore Tourist Spots");
    tabs->addTab(setupTrekTab(),      "Plan a Trek");
    tabs->addTab(setupBudgetTab(),    "Budget Calculator");
    tabs->addTab(setupRouteTab(),     "Route Optimizer");
    tabs->addTab(setupEmergencyTab(), "Emergency Info");
    tabs->addTab(setupBookingsTab(),  "Bookings (MySQL)");
    setCentralWidget(tabs);

    // Show everything once at startup so the window isn't empty
    populateSpotsTable(backend.touristSpots);
}

MainWindow::~MainWindow() {}

// ══════════════════════════════════════════════════════════════
// TAB 1: Explore Tourist Spots
// ══════════════════════════════════════════════════════════════
QWidget* MainWindow::setupSpotsTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);

    QHBoxLayout *filterRow = new QHBoxLayout;

    categoryCombo = new QComboBox;
    categoryCombo->addItems({"All", "Adventure", "Cultural", "Religious", "Nature"});

    nameSearchEdit = new QLineEdit;
    nameSearchEdit->setPlaceholderText("Search by name...");

    maxBudgetSpin = new QDoubleSpinBox;
    maxBudgetSpin->setRange(0, 1000000);
    maxBudgetSpin->setSingleStep(500);
    maxBudgetSpin->setSpecialValueText("No limit");
    maxBudgetSpin->setSuffix(" NPR");

    searchSpotsBtn = new QPushButton("Search");

    filterRow->addWidget(new QLabel("Category:"));
    filterRow->addWidget(categoryCombo);
    filterRow->addWidget(nameSearchEdit);
    filterRow->addWidget(new QLabel("Max entry fee:"));
    filterRow->addWidget(maxBudgetSpin);
    filterRow->addWidget(searchSpotsBtn);

    spotsTable = new QTableWidget;
    styleTable(spotsTable);
    spotsTable->setColumnCount(6);
    spotsTable->setHorizontalHeaderLabels(
        {"Name", "Location", "Category", "Best Time", "Entry Fee (NPR)", "Description"});
    spotsTable->horizontalHeader()->setStretchLastSection(true);
    spotsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    spotsTable->setSelectionBehavior(QAbstractItemView::SelectRows);

    layout->addLayout(filterRow);
    layout->addWidget(spotsTable);

    connect(searchSpotsBtn, &QPushButton::clicked, this, &MainWindow::onSearchSpots);

    return page;
}

void MainWindow::populateSpotsTable(const std::vector<TouristSpot>& spots)
{
    spotsTable->setRowCount((int)spots.size());
    for (int i = 0; i < (int)spots.size(); i++) {
        const TouristSpot &s = spots[i];
        spotsTable->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(s.name)));
        spotsTable->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(s.location)));
        spotsTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(s.category)));
        spotsTable->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(s.bestTime)));
        spotsTable->setItem(i, 4, new QTableWidgetItem(QString::number(s.entryFee, 'f', 0)));
        spotsTable->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(s.description)));
    }
    spotsTable->resizeColumnsToContents();
}

void MainWindow::onSearchSpots()
{
    // Go through every tourist spot one at a time.
    // For each one, check 3 simple yes/no questions.
    // If the answer to all 3 is "yes", keep it in the results.

    QString wantedCategory = categoryCombo->currentText();      // e.g. "Nature" or "All"
    QString typedName = nameSearchEdit->text().toLower();       // what the user typed
    double maxFee = maxBudgetSpin->value();                     // 0 means "no limit"

    std::vector<TouristSpot> results;

    for (const TouristSpot &spot : backend.touristSpots) {

        bool categoryMatches = (wantedCategory == "All")
        || (QString::fromStdString(spot.category) == wantedCategory);

        bool nameMatches = typedName.isEmpty()
                           || QString::fromStdString(spot.name).toLower().contains(typedName);

        bool feeMatches = (maxFee == 0)
                          || (spot.entryFee <= maxFee);

        if (categoryMatches && nameMatches && feeMatches)
            results.push_back(spot);
    }

    populateSpotsTable(results);
}

// ══════════════════════════════════════════════════════════════
// TAB 2: Plan a Trek
// ══════════════════════════════════════════════════════════════
QWidget* MainWindow::setupTrekTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);

    QFormLayout *form = new QFormLayout;

    fitnessCombo = new QComboBox;
    fitnessCombo->addItems({"Beginner", "Intermediate", "Expert"});

    daysSpin = new QSpinBox;
    daysSpin->setRange(1, 60);
    daysSpin->setValue(7);

    trekBudgetSpin = new QDoubleSpinBox;
    trekBudgetSpin->setRange(0, 1000000);
    trekBudgetSpin->setSingleStep(1000);
    trekBudgetSpin->setValue(50000);
    trekBudgetSpin->setSuffix(" NPR");

    findTrekBtn = new QPushButton("Find Matching Trek");

    form->addRow("Fitness level:", fitnessCombo);
    form->addRow("Available days:", daysSpin);
    form->addRow("Budget:", trekBudgetSpin);
    form->addRow(findTrekBtn);

    treksTable = new QTableWidget;
    styleTable(treksTable);
    treksTable->setColumnCount(7);
    treksTable->setHorizontalHeaderLabels(
        {"Name", "Days", "Difficulty", "Max Altitude (m)", "Cost (NPR)", "Best Season", "Permit Required"});
    treksTable->horizontalHeader()->setStretchLastSection(true);
    treksTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    treksTable->setSelectionBehavior(QAbstractItemView::SelectRows);

    layout->addLayout(form);
    layout->addWidget(treksTable);

    connect(findTrekBtn, &QPushButton::clicked, this, &MainWindow::onFindTrek);

    return page;
}

void MainWindow::populateTreksTable(const std::vector<TrekRoute>& treks)
{
    treksTable->setRowCount((int)treks.size());
    for (int i = 0; i < (int)treks.size(); i++) {
        const TrekRoute &t = treks[i];
        treksTable->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(t.name)));
        treksTable->setItem(i, 1, new QTableWidgetItem(QString::number(t.daysRequired)));
        treksTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(t.difficulty)));
        treksTable->setItem(i, 3, new QTableWidgetItem(QString::number(t.maxAltitude, 'f', 0)));
        treksTable->setItem(i, 4, new QTableWidgetItem(QString::number(t.estimatedCost, 'f', 0)));
        treksTable->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(t.bestSeason)));
        treksTable->setItem(i, 6, new QTableWidgetItem(t.permitRequired ? "Yes" : "No"));
    }
    treksTable->resizeColumnsToContents();
}

void MainWindow::onFindTrek()
{
    UserProfile user(
        0,
        "User",
        fitnessCombo->currentText().toStdString(),
        daysSpin->value(),
        trekBudgetSpin->value()
        );

    std::vector<TrekRoute> matches = backend.recommendRoutes(user);
    populateTreksTable(matches);

    if (matches.empty())
        QMessageBox::information(this, "No Matches",
                                 "No trek matched those exact criteria. Try increasing your budget or available days.");
}

// ══════════════════════════════════════════════════════════════
// TAB 3: Budget Calculator
// ══════════════════════════════════════════════════════════════
QWidget* MainWindow::setupBudgetTab()
{
    QWidget *page = new QWidget;
    QHBoxLayout *layout = new QHBoxLayout(page);

    // Left side: inputs
    QWidget *left = new QWidget;
    QFormLayout *form = new QFormLayout(left);

    budgetTrekCombo = new QComboBox;
    for (const TrekRoute &t : backend.trekRoutes)
        budgetTrekCombo->addItem(QString::fromStdString(t.name));

    budgetSpotsList = new QListWidget;
    for (const TouristSpot &s : backend.touristSpots) {
        QListWidgetItem *item = new QListWidgetItem(
            QString::fromStdString(s.name) + "  (" + QString::number(s.entryFee, 'f', 0) + " NPR)");
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
        budgetSpotsList->addItem(item);
    }

    budgetDaysSpin = new QSpinBox;
    budgetDaysSpin->setRange(1, 60);
    budgetDaysSpin->setValue(7);

    accommodationCombo = new QComboBox;
    accommodationCombo->addItems({"budget", "standard", "luxury"});

    numPeopleSpin = new QSpinBox;
    numPeopleSpin->setRange(1, 20);
    numPeopleSpin->setValue(1);

    calculateBudgetBtn = new QPushButton("Calculate Total Cost");
    saveItineraryBtn = new QPushButton("Save Itinerary to File");
    loadItinerariesBtn = new QPushButton("View Saved Itineraries");

    form->addRow("Trek route:", budgetTrekCombo);
    form->addRow("Tourist spots to visit:", budgetSpotsList);
    form->addRow("Number of days:", budgetDaysSpin);
    form->addRow("Accommodation type:", accommodationCombo);
    form->addRow("Number of people:", numPeopleSpin);
    form->addRow(calculateBudgetBtn);
    form->addRow(saveItineraryBtn);
    form->addRow(loadItinerariesBtn);

    // Right side: results
    budgetResultText = new QTextEdit;
    budgetResultText->setReadOnly(true);
    budgetResultText->setPlaceholderText("Cost breakdown will appear here.");

    layout->addWidget(left, 2);
    layout->addWidget(budgetResultText, 1);

    connect(calculateBudgetBtn, &QPushButton::clicked, this, &MainWindow::onCalculateBudget);
    connect(saveItineraryBtn, &QPushButton::clicked, this, &MainWindow::onSaveItinerary);
    connect(loadItinerariesBtn, &QPushButton::clicked, this, &MainWindow::onLoadItineraries);

    return page;
}

void MainWindow::onCalculateBudget()
{
    if (backend.trekRoutes.empty()) {
        QMessageBox::warning(this, "No Data", "No trek routes are loaded.");
        return;
    }

    int trekIndex = budgetTrekCombo->currentIndex();
    TrekRoute selectedTrek = backend.trekRoutes[trekIndex];

    std::vector<TouristSpot> selectedSpots;
    for (int i = 0; i < budgetSpotsList->count(); i++) {
        if (budgetSpotsList->item(i)->checkState() == Qt::Checked)
            selectedSpots.push_back(backend.touristSpots[i]);
    }

    BudgetCalculator::CostBreakdown b = backend.calculateBudget(
        selectedTrek,
        selectedSpots,
        budgetDaysSpin->value(),
        accommodationCombo->currentText().toStdString(),
        numPeopleSpin->value()
        );

    // Remember this calculation so the Save button can build
    // a real Itinerary + Transaction record out of it.
    hasCalculatedBudget = true;
    lastSelectedTrek = selectedTrek;
    lastSelectedSpots = selectedSpots;
    lastTotalCost = b.totalNPR;

    QString result;
    result += "Trek: " + QString::fromStdString(selectedTrek.name) + "\n\n";
    result += QString("Trek cost:       %1 NPR\n").arg(b.trekCost, 0, 'f', 0);
    result += QString("Entry fees:      %1 NPR\n").arg(b.entryFees, 0, 'f', 0);
    result += QString("Accommodation:   %1 NPR\n").arg(b.accommodation, 0, 'f', 0);
    result += QString("Food:            %1 NPR\n").arg(b.food, 0, 'f', 0);
    result += QString("Transport:       %1 NPR\n").arg(b.transport, 0, 'f', 0);
    result += "----------------------------\n";
    result += QString("TOTAL:           %1 NPR\n").arg(b.totalNPR, 0, 'f', 0);
    result += QString("                 (~%1 USD)\n").arg(b.totalUSD, 0, 'f', 2);

    budgetResultText->setText(result);
}

// ══════════════════════════════════════════════════════════════
// TAB 4: Route Optimizer (Dijkstra)
// ══════════════════════════════════════════════════════════════
QWidget* MainWindow::setupRouteTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);

    QFormLayout *form = new QFormLayout;

    startCityCombo = new QComboBox;
    destCityCombo = new QComboBox;

    std::vector<string> cities = routeOptimizer.getAllCities();
    QStringList cityList;
    for (const string &c : cities)
        cityList << QString::fromStdString(c);
    cityList.sort();

    startCityCombo->addItems(cityList);
    destCityCombo->addItems(cityList);

    findRouteBtn = new QPushButton("Find Cheapest Route (Dijkstra)");

    form->addRow("From:", startCityCombo);
    form->addRow("To:", destCityCombo);
    form->addRow(findRouteBtn);

    routeResultText = new QTextEdit;
    routeResultText->setReadOnly(true);
    routeResultText->setPlaceholderText("Route details will appear here.");

    layout->addLayout(form);
    layout->addWidget(routeResultText);

    connect(findRouteBtn, &QPushButton::clicked, this, &MainWindow::onFindRoute);

    return page;
}

void MainWindow::onFindRoute()
{
    string start = startCityCombo->currentText().toStdString();
    string dest = destCityCombo->currentText().toStdString();

    RouteResult result = routeOptimizer.findCheapestRoute(start, dest);

    if (!result.found) {
        routeResultText->setText("No route found between these two locations.");
        return;
    }

    QString pathStr;
    for (size_t i = 0; i < result.path.size(); i++) {
        pathStr += QString::fromStdString(result.path[i]);
        if (i != result.path.size() - 1)
            pathStr += "  ->  ";
    }

    QString output;
    output += "Route:\n" + pathStr + "\n\n";
    output += QString("Total transport cost: %1 NPR\n").arg(result.totalCost, 0, 'f', 0);
    output += QString("Total distance:       %1 km\n").arg(result.totalDistance, 0, 'f', 0);

    routeResultText->setText(output);
}

// ══════════════════════════════════════════════════════════════
// TAB 5: Emergency Info
// ══════════════════════════════════════════════════════════════
QWidget* MainWindow::setupEmergencyTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);

    QHBoxLayout *row = new QHBoxLayout;
    regionCombo = new QComboBox;
    for (const string &r : backend.getAllEmergencyRegions())
        regionCombo->addItem(QString::fromStdString(r));

    showEmergencyBtn = new QPushButton("Show Emergency Info");

    row->addWidget(new QLabel("Region:"));
    row->addWidget(regionCombo);
    row->addWidget(showEmergencyBtn);

    emergencyResultText = new QTextEdit;
    emergencyResultText->setReadOnly(true);
    emergencyResultText->setPlaceholderText("Emergency contact details will appear here.");

    layout->addLayout(row);
    layout->addWidget(emergencyResultText);

    connect(showEmergencyBtn, &QPushButton::clicked, this, &MainWindow::onShowEmergency);

    return page;
}

void MainWindow::onShowEmergency()
{
    string region = regionCombo->currentText().toStdString();
    EmergencyInfo info = backend.getEmergencyInfo(region);

    if (info.contactName.empty()) {
        emergencyResultText->setText("No emergency info found for this region.");
        return;
    }

    QString output;
    output += "Region:   " + QString::fromStdString(info.region) + "\n";
    output += "Contact:  " + QString::fromStdString(info.contactName) + "\n";
    output += "Phone:    " + QString::fromStdString(info.phoneNumber) + "\n";
    output += "Hospital: " + QString::fromStdString(info.hospitalName) + "\n\n";
    output += "Altitude sickness warning:\n" + QString::fromStdString(info.altitudeSicknessWarning);

    emergencyResultText->setText(output);
}

// ══════════════════════════════════════════════════════════════
// Save / Load Itinerary (plain text file, using fstream)
// ══════════════════════════════════════════════════════════════
void MainWindow::onSaveItinerary()
{
    if (!hasCalculatedBudget) {
        QMessageBox::warning(this, "Nothing to Save",
                             "Calculate a budget first, then save it.");
        return;
    }

    string timestamp = QDateTime::currentDateTime()
                           .toString("yyyy-MM-dd hh:mm:ss").toStdString();

    // Build an actual Itinerary object with linked Transaction records -
    // this matches the ER diagram: Itinerary -> Transaction -> TrekRoute/TouristSpot
    Itinerary itinerary = backend.createItinerary(
        currentUserId, // the actual logged-in user, from LoginDialog
        lastSelectedTrek,
        lastSelectedSpots,
        lastTotalCost,
        timestamp
        );

    // Build a readable summary of the Itinerary + its Transactions to persist
    QString text;
    text += QString("Itinerary #%1\n").arg(itinerary.itineraryId);
    text += QString("User ID: %1\n").arg(itinerary.userId);
    text += QString("Total Cost: %1 NPR\n").arg(itinerary.totalCost, 0, 'f', 0);
    text += QString("Created: %1\n\n").arg(QString::fromStdString(itinerary.createdDate));
    text += "Linked Transactions:\n";
    for (const Transaction &t : itinerary.transactions) {
        text += QString("  Transaction #%1 -> %2 (ref id %3)\n")
        .arg(t.transactionId)
            .arg(QString::fromStdString(t.type))
            .arg(t.refId);
    }
    text += "\nFull Cost Breakdown:\n" + budgetResultText->toPlainText();

    bool ok = backend.saveItinerary(text.toStdString(), timestamp);

    if (ok)
        QMessageBox::information(this, "Saved",
                                 QString("Itinerary #%1 saved with %2 linked transactions.")
                                     .arg(itinerary.itineraryId)
                                     .arg(itinerary.transactions.size()));
    else
        QMessageBox::critical(this, "Error", "Could not save the itinerary.");
}

void MainWindow::onLoadItineraries()
{
    string content = backend.loadItineraries();

    if (content.empty()) {
        QMessageBox::information(this, "No Saved Itineraries",
                                 "No itineraries.txt file found yet. Save one first!");
        return;
    }

    // A QMessageBox can't scroll and can grow taller than the screen once
    // itineraries pile up, sometimes hiding its own Close button. Use a
    // proper resizable dialog with a scrollable text box instead.
    QDialog *dialog = new QDialog(this);
    dialog->setWindowTitle("Saved Itineraries");
    dialog->resize(600, 500);
    dialog->setAttribute(Qt::WA_DeleteOnClose); // cleans itself up when closed

    QVBoxLayout *layout = new QVBoxLayout(dialog);

    QTextEdit *textBox = new QTextEdit;
    textBox->setReadOnly(true);
    textBox->setText(QString::fromStdString(content));
    layout->addWidget(textBox);

    QPushButton *closeBtn = new QPushButton("Close");
    layout->addWidget(closeBtn);
    connect(closeBtn, &QPushButton::clicked, dialog, &QDialog::accept);

    dialog->exec(); // shows it modally, scrollbar appears automatically if needed
}

// ══════════════════════════════════════════════════════════════
// TAB 6: Bookings (MySQL) - uses Users, Guides, Bookings, Permits,
// Reviews tables, the View_Booking_Details VIEW, and all 4 stored
// procedures (sp_create_booking, sp_confirm_booking, sp_cancel_booking,
// sp_assign_guide) from the friend's schema.
// ══════════════════════════════════════════════════════════════
QWidget* MainWindow::setupBookingsTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *outer = new QVBoxLayout(page);

    QScrollArea *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    QWidget *inner = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(inner);

    // ── Group A: Create a Booking (sp_create_booking) ──────────
    QGroupBox *bookingGroup = new QGroupBox("Create a booking (calls sp_create_booking)");
    QFormLayout *bookingForm = new QFormLayout(bookingGroup);

    bookingUserCombo = new QComboBox;
    for (const UserRow &u : mysqlManager.fetchUsers())
        bookingUserCombo->addItem(QString::fromStdString(u.name), u.userId);
    int bookingUserIndex = bookingUserCombo->findData(currentUserId);
    if (bookingUserIndex >= 0)
        bookingUserCombo->setCurrentIndex(bookingUserIndex);
    bookingUserCombo->setEnabled(false); // you can only book as yourself, not another user

    bookingTrekCombo = new QComboBox;
    for (const TrekRoute &t : backend.trekRoutes)
        bookingTrekCombo->addItem(QString::fromStdString(t.name), t.trekId);

    bookingDateEdit = new QDateEdit(QDate::currentDate());
    bookingDateEdit->setCalendarPopup(true);

    bookingPeopleSpin = new QSpinBox;
    bookingPeopleSpin->setRange(1, 20);
    bookingPeopleSpin->setValue(1);

    createBookingBtn = new QPushButton("Create Booking");
    bookingResultLabel = new QLabel("");

    bookingForm->addRow("Book as user:", bookingUserCombo);
    bookingForm->addRow("Trek:", bookingTrekCombo);
    bookingForm->addRow("Start date:", bookingDateEdit);
    bookingForm->addRow("Number of people:", bookingPeopleSpin);
    bookingForm->addRow(createBookingBtn);
    bookingForm->addRow(bookingResultLabel);

    connect(createBookingBtn, &QPushButton::clicked, this, &MainWindow::onCreateBooking);

    // ── Group B: All Bookings (View_Booking_Details + 3 procedures) ──
    QGroupBox *bookingsListGroup = new QGroupBox("All bookings (View_Booking_Details)");
    QVBoxLayout *bookingsListLayout = new QVBoxLayout(bookingsListGroup);

    bookingsTable = new QTableWidget;
    styleTable(bookingsTable);
    bookingsTable->setMinimumHeight(180);
    bookingsTable->setColumnCount(10);
    bookingsTable->setHorizontalHeaderLabels(
        {"ID", "User", "Trek", "Region", "Difficulty", "Start Date", "People", "Total Cost", "Status", "Guides"});
    bookingsTable->horizontalHeader()->setStretchLastSection(true);
    bookingsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    bookingsTable->setSelectionBehavior(QAbstractItemView::SelectRows);

    QHBoxLayout *bookingActionsRow = new QHBoxLayout;
    refreshBookingsBtn = new QPushButton("Refresh");
    confirmBookingBtn = new QPushButton("Confirm Selected");
    cancelBookingBtn = new QPushButton("Cancel Selected");
    assignGuideCombo = new QComboBox;
    for (const Guide &g : mysqlManager.fetchGuides())
        assignGuideCombo->addItem(QString::fromStdString(g.name), g.guideId);
    assignGuideBtn = new QPushButton("Assign Guide to Selected");

    bookingActionsRow->addWidget(refreshBookingsBtn);
    bookingActionsRow->addWidget(confirmBookingBtn);
    bookingActionsRow->addWidget(cancelBookingBtn);
    bookingActionsRow->addWidget(assignGuideCombo);
    bookingActionsRow->addWidget(assignGuideBtn);

    bookingsListLayout->addWidget(bookingsTable);
    bookingsListLayout->addLayout(bookingActionsRow);

    connect(refreshBookingsBtn, &QPushButton::clicked, this, &MainWindow::onRefreshBookings);
    connect(confirmBookingBtn, &QPushButton::clicked, this, &MainWindow::onConfirmBooking);
    connect(cancelBookingBtn, &QPushButton::clicked, this, &MainWindow::onCancelBooking);
    connect(assignGuideBtn, &QPushButton::clicked, this, &MainWindow::onAssignGuide);

    // ── Group C: Guides (reference table) ───────────────────────
    QGroupBox *guidesGroup = new QGroupBox("Guides");
    QVBoxLayout *guidesLayout = new QVBoxLayout(guidesGroup);
    guidesTable = new QTableWidget;
    styleTable(guidesTable);
    guidesTable->setMinimumHeight(140);
    guidesTable->setColumnCount(6);
    guidesTable->setHorizontalHeaderLabels(
        {"Name", "License", "Languages", "Experience (yrs)", "Rating", "Contact"});
    guidesTable->horizontalHeader()->setStretchLastSection(true);
    guidesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    guidesLayout->addWidget(guidesTable);

    // ── Group D: Reviews (+ trg_reviews_before_insert trigger) ──
    QGroupBox *reviewsGroup = new QGroupBox("Reviews (protected by trg_reviews_before_insert)");
    QVBoxLayout *reviewsLayout = new QVBoxLayout(reviewsGroup);

    QHBoxLayout *reviewTrekRow = new QHBoxLayout;
    reviewsTrekCombo = new QComboBox;
    for (const TrekRoute &t : backend.trekRoutes)
        reviewsTrekCombo->addItem(QString::fromStdString(t.name), t.trekId);
    loadReviewsBtn = new QPushButton("Load Reviews");
    reviewTrekRow->addWidget(new QLabel("Trek:"));
    reviewTrekRow->addWidget(reviewsTrekCombo);
    reviewTrekRow->addWidget(loadReviewsBtn);

    reviewsTable = new QTableWidget;
    styleTable(reviewsTable);
    reviewsTable->setMinimumHeight(140);
    reviewsTable->setColumnCount(4);
    reviewsTable->setHorizontalHeaderLabels({"User", "Rating", "Comment", "Date"});
    reviewsTable->horizontalHeader()->setStretchLastSection(true);
    reviewsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    QFormLayout *addReviewForm = new QFormLayout;
    reviewUserCombo = new QComboBox;
    for (const UserRow &u : mysqlManager.fetchUsers())
        reviewUserCombo->addItem(QString::fromStdString(u.name), u.userId);
    int reviewUserIndex = reviewUserCombo->findData(currentUserId);
    if (reviewUserIndex >= 0)
        reviewUserCombo->setCurrentIndex(reviewUserIndex);
    reviewUserCombo->setEnabled(false); // you can only review as yourself, not another user
    reviewRatingSpin = new QSpinBox;
    reviewRatingSpin->setRange(1, 5);
    reviewRatingSpin->setValue(5);
    reviewCommentEdit = new QLineEdit;
    reviewCommentEdit->setPlaceholderText("Write a short comment...");
    submitReviewBtn = new QPushButton("Submit Review");

    addReviewForm->addRow("Review as user:", reviewUserCombo);
    addReviewForm->addRow("Rating:", reviewRatingSpin);
    addReviewForm->addRow("Comment:", reviewCommentEdit);
    addReviewForm->addRow(submitReviewBtn);

    reviewsLayout->addLayout(reviewTrekRow);
    reviewsLayout->addWidget(reviewsTable);
    reviewsLayout->addLayout(addReviewForm);

    connect(loadReviewsBtn, &QPushButton::clicked, this, &MainWindow::onLoadReviews);
    connect(submitReviewBtn, &QPushButton::clicked, this, &MainWindow::onSubmitReview);

    // Assemble
    layout->addWidget(bookingGroup);
    layout->addWidget(bookingsListGroup);
    layout->addWidget(guidesGroup);
    layout->addWidget(reviewsGroup);

    scroll->setWidget(inner);
    outer->addWidget(scroll);

    // Populate the read-heavy tables immediately so the tab isn't empty
    populateBookingsTable(mysqlManager.fetchBookingDetails());
    populateGuidesTable(mysqlManager.fetchGuides());

    return page;
}

void MainWindow::populateBookingsTable(const std::vector<BookingDetail>& bookings)
{
    bookingsTable->setRowCount((int)bookings.size());
    for (int i = 0; i < (int)bookings.size(); i++) {
        const BookingDetail &b = bookings[i];
        bookingsTable->setItem(i, 0, new QTableWidgetItem(QString::number(b.bookingId)));
        bookingsTable->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(b.userName)));
        bookingsTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(b.trekName)));
        bookingsTable->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(b.region)));
        bookingsTable->setItem(i, 4, new QTableWidgetItem(QString::fromStdString(b.difficultyLevel)));
        bookingsTable->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(b.startDate)));
        bookingsTable->setItem(i, 6, new QTableWidgetItem(QString::number(b.numPeople)));
        bookingsTable->setItem(i, 7, new QTableWidgetItem(QString::number(b.totalCost, 'f', 2)));
        bookingsTable->setItem(i, 8, new QTableWidgetItem(QString::fromStdString(b.status)));
        bookingsTable->setItem(i, 9, new QTableWidgetItem(QString::fromStdString(b.assignedGuides)));
    }
    bookingsTable->resizeColumnsToContents();
}

void MainWindow::populateGuidesTable(const std::vector<Guide>& guides)
{
    guidesTable->setRowCount((int)guides.size());
    for (int i = 0; i < (int)guides.size(); i++) {
        const Guide &g = guides[i];
        guidesTable->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(g.name)));
        guidesTable->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(g.licenseNumber)));
        guidesTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(g.languages)));
        guidesTable->setItem(i, 3, new QTableWidgetItem(QString::number(g.experienceYears)));
        guidesTable->setItem(i, 4, new QTableWidgetItem(QString::number(g.rating, 'f', 2)));
        guidesTable->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(g.contact)));
    }
    guidesTable->resizeColumnsToContents();
}

void MainWindow::populateReviewsTable(const std::vector<Review>& reviews)
{
    reviewsTable->setRowCount((int)reviews.size());
    for (int i = 0; i < (int)reviews.size(); i++) {
        const Review &r = reviews[i];
        reviewsTable->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(r.userName)));
        reviewsTable->setItem(i, 1, new QTableWidgetItem(QString::number(r.rating)));
        reviewsTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(r.comment)));
        reviewsTable->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(r.reviewedAt)));
    }
    reviewsTable->resizeColumnsToContents();
}

void MainWindow::styleTable(QTableWidget *table)
{
    // Gives every table breathing room instead of text crammed edge-to-edge.
    table->setStyleSheet(
        "QTableWidget::item { padding: 8px; }"
        "QHeaderView::section { padding: 8px; font-weight: bold; }"
        );
    table->verticalHeader()->setDefaultSectionSize(34); // taller rows
    table->setAlternatingRowColors(true);
}

void MainWindow::onCreateBooking()
{
    int userId = bookingUserCombo->currentData().toInt();
    int trekId = bookingTrekCombo->currentData().toInt();
    QString date = bookingDateEdit->date().toString("yyyy-MM-dd");
    int people = bookingPeopleSpin->value();

    pair<int, double> result = mysqlManager.createBooking(userId, trekId, date, people);

    if (result.first == -1) {
        bookingResultLabel->setText("Booking failed - check MySQL connection.");
        QMessageBox::warning(this, "Booking Failed", "Could not create booking. Is MySQL running?");
    } else {
        bookingResultLabel->setText(
            QString("Booking #%1 created - cost: %2").arg(result.first).arg(result.second, 0, 'f', 2));
        populateBookingsTable(mysqlManager.fetchBookingDetails());
    }
}

void MainWindow::onRefreshBookings()
{
    populateBookingsTable(mysqlManager.fetchBookingDetails());
}

void MainWindow::onConfirmBooking()
{
    int row = bookingsTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "No Selection", "Select a booking first.");
        return;
    }
    int bookingId = bookingsTable->item(row, 0)->text().toInt();
    bool ok = mysqlManager.confirmBooking(bookingId);
    if (ok) {
        populateBookingsTable(mysqlManager.fetchBookingDetails());
        QMessageBox::information(this, "Confirmed", QString("Booking #%1 confirmed.").arg(bookingId));
    } else {
        QMessageBox::warning(this, "Failed", "Could not confirm booking.");
    }
}

void MainWindow::onCancelBooking()
{
    int row = bookingsTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "No Selection", "Select a booking first.");
        return;
    }
    int bookingId = bookingsTable->item(row, 0)->text().toInt();

    // Confirm before cancelling - this changes real data, so make sure
    // it wasn't an accidental click.
    int choice = QMessageBox::question(this, "Cancel Booking",
                                       QString("Cancel booking #%1? This calls sp_cancel_booking and cannot be undone.").arg(bookingId),
                                       QMessageBox::Yes | QMessageBox::No);

    if (choice != QMessageBox::Yes)
        return;

    bool ok = mysqlManager.cancelBooking(bookingId);
    if (ok) {
        populateBookingsTable(mysqlManager.fetchBookingDetails());
        QMessageBox::information(this, "Cancelled", QString("Booking #%1 cancelled.").arg(bookingId));
    } else {
        QMessageBox::warning(this, "Failed", "Could not cancel booking.");
    }
}

void MainWindow::onAssignGuide()
{
    int row = bookingsTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "No Selection", "Select a booking first.");
        return;
    }
    int bookingId = bookingsTable->item(row, 0)->text().toInt();
    int guideId = assignGuideCombo->currentData().toInt();

    bool ok = mysqlManager.assignGuide(bookingId, guideId);
    if (ok)
        populateBookingsTable(mysqlManager.fetchBookingDetails());
    else
        QMessageBox::warning(this, "Failed", "Could not assign guide.");
}

void MainWindow::onLoadReviews()
{
    int trekId = reviewsTrekCombo->currentData().toInt();
    populateReviewsTable(mysqlManager.fetchReviews(trekId));
}

void MainWindow::onSubmitReview()
{
    int userId = reviewUserCombo->currentData().toInt();
    int trekId = reviewsTrekCombo->currentData().toInt();
    int rating = reviewRatingSpin->value();
    QString comment = reviewCommentEdit->text();

    QString errorMessage;
    bool ok = mysqlManager.addReview(userId, trekId, rating, comment, errorMessage);

    if (ok) {
        QMessageBox::information(this, "Review Added", "Review submitted successfully.");
        populateReviewsTable(mysqlManager.fetchReviews(trekId));
        reviewCommentEdit->clear();
    } else {
        QMessageBox::warning(this, "Review Blocked",
                             "The database rejected this review:\n\n" + errorMessage);
    }
}