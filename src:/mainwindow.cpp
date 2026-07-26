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

MainWindow::MainWindow(int userId, QString userName, QString userEmail, QWidget *parent)
    : QMainWindow(parent), currentUserId(userId), currentUserName(userName), currentUserEmail(userEmail)
{
    setWindowTitle("Nepal Tourism & Trek Planner");
    resize(1200, 820);

    loadAllData(backend);

    // ── Central layout: a persistent "Your Trip" bar sits above the tabs
    //    so whatever the user has picked stays visible no matter which
    //    tab they're on. ─────────────────────────────────────────────
    QWidget *central = new QWidget(this);
    QVBoxLayout *centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);

    tripBar = new QFrame;
    tripBar->setStyleSheet(
        "QFrame { background-color: #23342f; border-bottom: 2px solid #2f7d6c; }"
        );
    QHBoxLayout *tripBarLayout = new QHBoxLayout(tripBar);
    tripBarLayout->setContentsMargins(16, 10, 16, 10);

    tripBarLabel = new QLabel("No trip planned yet - pick a trek under \"Plan a Trek\" to get started.");
    tripBarLabel->setStyleSheet("color: #cfe8e0; font-weight: bold;");
    tripBarBookBtn = new QPushButton("Book This Trip");
    tripBarBookBtn->setVisible(false);

    tripBarLayout->addWidget(tripBarLabel, 1);
    tripBarLayout->addWidget(tripBarBookBtn);
    connect(tripBarBookBtn, &QPushButton::clicked, this, &MainWindow::onProceedToBooking);

    tabs = new QTabWidget;
    tabs->addTab(setupSpotsTab(),     "Explore");
    tabs->addTab(setupTrekTab(),      "Plan a Trek");
    tabs->addTab(setupBudgetTab(),    "Budget Calculator");
    tabs->addTab(setupRouteTab(),     "Route Finder");
    tabs->addTab(setupEmergencyTab(), "Emergency Info");
    tabs->addTab(setupBookingsTab(),  "My Bookings");
    tabs->addTab(setupProfileTab(),   "Profile");

    centralLayout->addWidget(tripBar);
    centralLayout->addWidget(tabs);
    setCentralWidget(central);

    populateSpotsTable(backend.touristSpots);

    // Whenever the Route Finder tab is opened, quietly pre-fill the
    // destination based on whatever trek is currently selected.
    connect(tabs, &QTabWidget::currentChanged, this, [this](int index) {
        if (index == 3) applyTripToRouteTab();
        if (index == 6) refreshProfileTripSummary();
    });
}

MainWindow::~MainWindow() {}

// ══════════════════════════════════════════════════════════════
// TAB 7: Profile - account info, password, current trip, logout
// ══════════════════════════════════════════════════════════════
QWidget* MainWindow::setupProfileTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);

    // ── Account info ────────────────────────────────────────────
    QGroupBox *infoGroup = new QGroupBox("Account Information");
    QFormLayout *infoForm = new QFormLayout(infoGroup);

    MySqlManager::UserProfileData data = mysqlManager.fetchUserProfile(currentUserId);

    profileNameEdit = new QLineEdit(data.name.isEmpty() ? currentUserName : data.name);
    profileEmailLabel = new QLabel(data.email.isEmpty() ? currentUserEmail : data.email);
    profileEmailLabel->setStyleSheet("color: #888891;");
    profileNationalityEdit = new QLineEdit(data.nationality);
    profileNationalityEdit->setPlaceholderText("e.g. Nepal");
    profileContactEdit = new QLineEdit(data.contact);
    profileContactEdit->setPlaceholderText("Phone number");

    infoForm->addRow("Name:", profileNameEdit);
    infoForm->addRow("Email:", profileEmailLabel);
    infoForm->addRow("Nationality:", profileNationalityEdit);
    infoForm->addRow("Contact:", profileContactEdit);

    saveProfileBtn = new QPushButton("Save Changes");
    profileStatusLabel = new QLabel("");
    profileStatusLabel->setWordWrap(true);
    infoForm->addRow(saveProfileBtn);
    infoForm->addRow(profileStatusLabel);

    connect(saveProfileBtn, &QPushButton::clicked, this, &MainWindow::onSaveProfile);

    // ── Change password ─────────────────────────────────────────
    QGroupBox *passwordGroup = new QGroupBox("Change Password");
    QFormLayout *passwordForm = new QFormLayout(passwordGroup);

    currentPasswordEdit = new QLineEdit;
    currentPasswordEdit->setEchoMode(QLineEdit::Password);
    newPasswordEdit = new QLineEdit;
    newPasswordEdit->setEchoMode(QLineEdit::Password);
    confirmPasswordEdit = new QLineEdit;
    confirmPasswordEdit->setEchoMode(QLineEdit::Password);

    passwordForm->addRow("Current password:", currentPasswordEdit);
    passwordForm->addRow("New password:", newPasswordEdit);
    passwordForm->addRow("Confirm new password:", confirmPasswordEdit);

    changePasswordBtn = new QPushButton("Update Password");
    passwordStatusLabel = new QLabel("");
    passwordStatusLabel->setWordWrap(true);
    passwordForm->addRow(changePasswordBtn);
    passwordForm->addRow(passwordStatusLabel);

    connect(changePasswordBtn, &QPushButton::clicked, this, &MainWindow::onChangePassword);

    // ── Current trip summary ────────────────────────────────────
    QGroupBox *tripGroup = new QGroupBox("Your Current Trip");
    QVBoxLayout *tripLayout = new QVBoxLayout(tripGroup);
    profileTripLabel = new QLabel("No trip planned yet.");
    profileTripLabel->setWordWrap(true);
    tripLayout->addWidget(profileTripLabel);

    // ── Log out ──────────────────────────────────────────────────
    logoutBtn = new QPushButton("Log Out");
    logoutBtn->setStyleSheet("background-color: #7a3f3f;");
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogout);

    layout->addWidget(infoGroup);
    layout->addWidget(passwordGroup);
    layout->addWidget(tripGroup);
    layout->addStretch();
    layout->addWidget(logoutBtn);

    // Wrapped in a scroll area so Logout is always reachable, even on
    // a smaller screen or with a long trip summary.
    QScrollArea *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(page);
    return scroll;
}

void MainWindow::onSaveProfile()
{
    QString errorMessage;
    // Empty current/new password here means "don't touch the password" -
    // that's handled separately by the Change Password section below.
    bool ok = mysqlManager.updateUserProfile(
        currentUserId, profileNameEdit->text(), profileNationalityEdit->text(),
        profileContactEdit->text(), "", "", errorMessage);

    if (!ok) {
        profileStatusLabel->setStyleSheet("color: #e07a5f;");
        profileStatusLabel->setText(errorMessage);
        return;
    }

    currentUserName = profileNameEdit->text();
    bookingAsLabel->setText(currentUserName);
    reviewAsLabel->setText(currentUserName);
    profileStatusLabel->setStyleSheet("color: #4fb8a2;");
    profileStatusLabel->setText("Saved.");
}

void MainWindow::onChangePassword()
{
    if (currentPasswordEdit->text().isEmpty() || newPasswordEdit->text().isEmpty()) {
        passwordStatusLabel->setStyleSheet("color: #e07a5f;");
        passwordStatusLabel->setText("Enter your current and new password.");
        return;
    }
    if (newPasswordEdit->text() != confirmPasswordEdit->text()) {
        passwordStatusLabel->setStyleSheet("color: #e07a5f;");
        passwordStatusLabel->setText("New passwords don't match.");
        return;
    }

    QString errorMessage;
    bool ok = mysqlManager.updateUserProfile(
        currentUserId, profileNameEdit->text(), profileNationalityEdit->text(),
        profileContactEdit->text(), currentPasswordEdit->text(), newPasswordEdit->text(),
        errorMessage);

    if (!ok) {
        passwordStatusLabel->setStyleSheet("color: #e07a5f;");
        passwordStatusLabel->setText(errorMessage);
        return;
    }

    currentPasswordEdit->clear();
    newPasswordEdit->clear();
    confirmPasswordEdit->clear();
    passwordStatusLabel->setStyleSheet("color: #4fb8a2;");
    passwordStatusLabel->setText("Password updated.");
}

void MainWindow::refreshProfileTripSummary()
{
    if (!profileTripLabel) return;

    if (!currentTrip.hasTrek) {
        profileTripLabel->setText("No trip planned yet - pick a trek under \"Plan a Trek\" to get started.");
        return;
    }

    QString text = QString("<b>%1</b><br>%2 day(s), %3 people")
                       .arg(QString::fromStdString(currentTrip.trek.name))
                       .arg(currentTrip.days)
                       .arg(currentTrip.people);

    if (!currentTrip.spots.empty()) {
        text += "<br><br>Spots included:<br>";
        for (const TouristSpot &s : currentTrip.spots)
            text += QString::fromStdString(s.name) + "<br>";
    }

    if (currentTrip.hasCalculatedCost)
        text += QString("<br><b>Estimated total: %1 NPR</b>").arg(currentTrip.totalCost, 0, 'f', 0);

    profileTripLabel->setText(text);
}

void MainWindow::onLogout()
{
    int choice = QMessageBox::question(this, "Log Out", "Log out of your account?",
                                       QMessageBox::Yes | QMessageBox::No);
    if (choice != QMessageBox::Yes) return;

    emit logoutRequested();
    close();
}

// ══════════════════════════════════════════════════════════════
// Trip-linking helpers - this is what ties the tabs together
// ══════════════════════════════════════════════════════════════
void MainWindow::updateTripBar()
{
    if (!currentTrip.hasTrek) {
        tripBarLabel->setText("No trip planned yet - pick a trek under \"Plan a Trek\" to get started.");
        tripBarBookBtn->setVisible(false);
        return;
    }

    QString text = QString("Your Trip: %1  ·  %2 day(s)  ·  %3 people")
                       .arg(QString::fromStdString(currentTrip.trek.name))
                       .arg(currentTrip.days)
                       .arg(currentTrip.people);

    if (currentTrip.hasCalculatedCost)
        text += QString("  ·  ~%1 NPR").arg(currentTrip.totalCost, 0, 'f', 0);

    tripBarLabel->setText(text);
    tripBarBookBtn->setVisible(currentTrip.hasCalculatedCost);
    refreshProfileTripSummary();
}

void MainWindow::applyTripToBudgetTab()
{
    if (!currentTrip.hasTrek) return;

    int index = budgetTrekCombo->findText(QString::fromStdString(currentTrip.trek.name));
    if (index >= 0)
        budgetTrekCombo->setCurrentIndex(index);

    budgetDaysSpin->setValue(currentTrip.days);
    numPeopleSpin->setValue(currentTrip.people);
}

void MainWindow::applyTripToBookingTab()
{
    if (!currentTrip.hasTrek) return;

    int index = bookingTrekCombo->findText(QString::fromStdString(currentTrip.trek.name));
    if (index >= 0)
        bookingTrekCombo->setCurrentIndex(index);

    bookingPeopleSpin->setValue(currentTrip.people);
}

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

    QLabel *hint = new QLabel("Tip: you'll pick which of these spots to visit later, in the Budget Calculator.");
    hint->setStyleSheet("color: #888891; font-size: 11px;");

    layout->addLayout(filterRow);
    layout->addWidget(spotsTable);
    layout->addWidget(hint);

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
    QString wantedCategory = categoryCombo->currentText();
    QString typedName = nameSearchEdit->text().toLower();
    double maxFee = maxBudgetSpin->value();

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
    treksTable->setSelectionMode(QAbstractItemView::SingleSelection);

    useTrekBtn = new QPushButton("Use This Trek \u2192");
    useTrekBtn->setEnabled(false);

    QLabel *hint = new QLabel("Select a trek in the table, then click \"Use This Trek\" to carry it into the Budget Calculator.");
    hint->setStyleSheet("color: #888891; font-size: 11px;");

    layout->addLayout(form);
    layout->addWidget(treksTable);
    layout->addWidget(hint);
    layout->addWidget(useTrekBtn);

    connect(findTrekBtn, &QPushButton::clicked, this, &MainWindow::onFindTrek);
    connect(useTrekBtn, &QPushButton::clicked, this, &MainWindow::onUseTrekForTrip);
    connect(treksTable, &QTableWidget::itemSelectionChanged, this, [this]() {
        useTrekBtn->setEnabled(treksTable->currentRow() >= 0);
    });

    return page;
}

void MainWindow::populateTreksTable(const std::vector<TrekRoute>& treks)
{
    treksTable->setRowCount((int)treks.size());
    for (int i = 0; i < (int)treks.size(); i++) {
        const TrekRoute &t = treks[i];
        QTableWidgetItem *nameItem = new QTableWidgetItem(QString::fromStdString(t.name));
        nameItem->setData(Qt::UserRole, t.trekId); // remember the trek id for "Use This Trek"
        treksTable->setItem(i, 0, nameItem);
        treksTable->setItem(i, 1, new QTableWidgetItem(QString::number(t.daysRequired)));
        treksTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(t.difficulty)));
        treksTable->setItem(i, 3, new QTableWidgetItem(QString::number(t.maxAltitude, 'f', 0)));
        treksTable->setItem(i, 4, new QTableWidgetItem(QString::number(t.estimatedCost, 'f', 0)));
        treksTable->setItem(i, 5, new QTableWidgetItem(QString::fromStdString(t.bestSeason)));
        treksTable->setItem(i, 6, new QTableWidgetItem(t.permitRequired ? "Yes" : "No"));
    }
    treksTable->resizeColumnsToContents();
    useTrekBtn->setEnabled(false);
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

void MainWindow::onUseTrekForTrip()
{
    int row = treksTable->currentRow();
    if (row < 0) return;

    int trekId = treksTable->item(row, 0)->data(Qt::UserRole).toInt();

    for (const TrekRoute &t : backend.trekRoutes) {
        if (t.trekId == trekId) {
            currentTrip.hasTrek = true;
            currentTrip.trek = t;
            currentTrip.days = t.daysRequired > 0 ? t.daysRequired : daysSpin->value();
            currentTrip.hasCalculatedCost = false; // needs recalculating for the new trek
            updateTripBar();

            applyTripToBudgetTab();
            tabs->setCurrentIndex(2); // Budget Calculator tab
            QMessageBox::information(this, "Trek Selected",
                                     QString("\"%1\" is now your active trip. Pick your spots and days in the Budget Calculator.")
                                         .arg(QString::fromStdString(t.name)));
            return;
        }
    }
}

// ══════════════════════════════════════════════════════════════
// TAB 3: Budget Calculator
// ══════════════════════════════════════════════════════════════
QWidget* MainWindow::setupBudgetTab()
{
    QWidget *page = new QWidget;
    QHBoxLayout *layout = new QHBoxLayout(page);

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
    saveItineraryBtn = new QPushButton("Save Itinerary");
    loadItinerariesBtn = new QPushButton("View Saved Itineraries");
    proceedToBookingBtn = new QPushButton("Book This Trip \u2192");
    proceedToBookingBtn->setEnabled(false);

    form->addRow("Trek route:", budgetTrekCombo);
    form->addRow("Tourist spots to visit:", budgetSpotsList);
    form->addRow("Number of days:", budgetDaysSpin);
    form->addRow("Accommodation type:", accommodationCombo);
    form->addRow("Number of people:", numPeopleSpin);
    form->addRow(calculateBudgetBtn);
    form->addRow(saveItineraryBtn);
    form->addRow(loadItinerariesBtn);
    form->addRow(proceedToBookingBtn);

    budgetResultText = new QTextEdit;
    budgetResultText->setReadOnly(true);
    budgetResultText->setPlaceholderText("Cost breakdown will appear here.");

    layout->addWidget(left, 2);
    layout->addWidget(budgetResultText, 1);

    connect(calculateBudgetBtn, &QPushButton::clicked, this, &MainWindow::onCalculateBudget);
    connect(saveItineraryBtn, &QPushButton::clicked, this, &MainWindow::onSaveItinerary);
    connect(loadItinerariesBtn, &QPushButton::clicked, this, &MainWindow::onLoadItineraries);
    connect(proceedToBookingBtn, &QPushButton::clicked, this, &MainWindow::onProceedToBooking);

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

    // This is the moment the trip becomes "real" - remember it so
    // Save Itinerary and My Bookings can both use it.
    currentTrip.hasTrek = true;
    currentTrip.trek = selectedTrek;
    currentTrip.spots = selectedSpots;
    currentTrip.days = budgetDaysSpin->value();
    currentTrip.people = numPeopleSpin->value();
    currentTrip.accommodation = accommodationCombo->currentText().toStdString();
    currentTrip.hasCalculatedCost = true;
    currentTrip.totalCost = b.totalNPR;

    proceedToBookingBtn->setEnabled(true);
    updateTripBar();

    // Built as HTML so the actual TOTAL stands out clearly instead of
    // looking like just another line item (that's what was confusing
    // about "Trek cost" before - it's only one component, not the total).
    QString html;
    html += QString("<h3 style='color:#4fb8a2;'>%1</h3>").arg(QString::fromStdString(selectedTrek.name));
    html += "<table style='width:100%; font-size:13px;'>";
    html += QString("<tr><td>Trek base cost</td><td align='right'>%1 NPR</td></tr>").arg(b.trekCost, 0, 'f', 0);
    html += QString("<tr><td>Entry fees</td><td align='right'>%1 NPR</td></tr>").arg(b.entryFees, 0, 'f', 0);
    html += QString("<tr><td>Accommodation</td><td align='right'>%1 NPR</td></tr>").arg(b.accommodation, 0, 'f', 0);
    html += QString("<tr><td>Food</td><td align='right'>%1 NPR</td></tr>").arg(b.food, 0, 'f', 0);
    html += QString("<tr><td>Transport</td><td align='right'>%1 NPR</td></tr>").arg(b.transport, 0, 'f', 0);
    html += "</table><hr>";
    html += QString("<p style='font-size:18px; font-weight:bold; color:#4fb8a2;'>Total: %1 NPR</p>")
                .arg(b.totalNPR, 0, 'f', 0);
    html += QString("<p style='color:#a8a8b0;'>(~%1 USD)</p>").arg(b.totalUSD, 0, 'f', 2);
    html += "<p style='color:#888891; font-size:11px;'>This is the total that will be used when you book this trip.</p>";

    budgetResultText->setHtml(html);
}

void MainWindow::onProceedToBooking()
{
    if (!currentTrip.hasCalculatedCost) {
        QMessageBox::information(this, "Calculate First",
                                 "Calculate your trip's cost first, then you can book it.");
        return;
    }

    applyTripToBookingTab();
    tabs->setCurrentIndex(5); // My Bookings tab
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

    // Kathmandu is the starting point for practically every trek in
    // Nepal, so default it there - the user only ever needs to change
    // "From" if they're genuinely starting somewhere else.
    int kathmanduIndex = startCityCombo->findText("Kathmandu");
    if (kathmanduIndex >= 0) startCityCombo->setCurrentIndex(kathmanduIndex);

    findRouteBtn = new QPushButton("Find Cheapest Route");

    form->addRow("From:", startCityCombo);
    form->addRow("To (auto-filled from your trip):", destCityCombo);
    form->addRow(findRouteBtn);

    routeResultText = new QTextEdit;
    routeResultText->setReadOnly(true);
    routeResultText->setPlaceholderText("Route details will appear here.");

    layout->addLayout(form);
    layout->addWidget(routeResultText);

    connect(findRouteBtn, &QPushButton::clicked, this, &MainWindow::onFindRoute);

    return page;
}

// Maps a trek's name to its actual endpoint in the RouteOptimizer's
// city graph, so the "To" field fills itself in once a trek is chosen
// instead of the user having to guess which city corresponds to it.
void MainWindow::applyTripToRouteTab()
{
    if (!currentTrip.hasTrek) return;

    QString name = QString::fromStdString(currentTrip.trek.name);
    QString destination;

    if (name.contains("Everest", Qt::CaseInsensitive))
        destination = "EBC";
    else if (name.contains("Annapurna", Qt::CaseInsensitive) && name.contains("Circuit", Qt::CaseInsensitive))
        destination = "Muktinath";
    else if (name.contains("Poon Hill", Qt::CaseInsensitive))
        destination = "Poon Hill";
    else if (name.contains("Langtang", Qt::CaseInsensitive))
        destination = "Kyanjin Gompa";
    else if (name.contains("Mustang", Qt::CaseInsensitive))
        destination = "Lo Manthang";

    if (destination.isEmpty()) return; // no mapping for this trek yet - leave as-is

    int index = destCityCombo->findText(destination);
    if (index >= 0)
        destCityCombo->setCurrentIndex(index);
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
// Save / Load Itinerary
// ══════════════════════════════════════════════════════════════
void MainWindow::onSaveItinerary()
{
    if (!currentTrip.hasCalculatedCost) {
        QMessageBox::warning(this, "Nothing to Save",
                             "Calculate a budget first, then save it.");
        return;
    }

    string timestamp = QDateTime::currentDateTime()
                           .toString("yyyy-MM-dd hh:mm:ss").toStdString();

    Itinerary itinerary = backend.createItinerary(
        currentUserId,
        currentTrip.trek,
        currentTrip.spots,
        currentTrip.totalCost,
        timestamp
        );

    QString text;
    text += QString("Itinerary #%1 - %2\n").arg(itinerary.itineraryId).arg(currentUserName);
    text += QString("Total Cost: %1 NPR\n").arg(itinerary.totalCost, 0, 'f', 0);
    text += QString("Created: %1\n\n").arg(QString::fromStdString(itinerary.createdDate));
    text += "Trek:\n";
    text += QString("  - %1 (%2 days)\n").arg(QString::fromStdString(currentTrip.trek.name)).arg(currentTrip.days);
    text += "\nTourist spots included:\n";
    if (currentTrip.spots.empty()) {
        text += "  (none selected)\n";
    } else {
        for (const TouristSpot &s : currentTrip.spots)
            text += QString("  - %1\n").arg(QString::fromStdString(s.name));
    }
    text += "\nFull Cost Breakdown:\n" + budgetResultText->toPlainText();

    bool ok = backend.saveItinerary(text.toStdString(), timestamp);

    if (ok)
        QMessageBox::information(this, "Saved",
                                 QString("Itinerary #%1 saved.").arg(itinerary.itineraryId));
    else
        QMessageBox::critical(this, "Error", "Could not save the itinerary.");
}

void MainWindow::onLoadItineraries()
{
    string content = backend.loadItineraries();

    if (content.empty()) {
        QMessageBox::information(this, "No Saved Itineraries",
                                 "No itineraries found yet. Save one first!");
        return;
    }

    QDialog *dialog = new QDialog(this);
    dialog->setWindowTitle("Saved Itineraries");
    dialog->resize(600, 500);
    dialog->setAttribute(Qt::WA_DeleteOnClose);

    QVBoxLayout *layout = new QVBoxLayout(dialog);

    QTextEdit *textBox = new QTextEdit;
    textBox->setReadOnly(true);
    textBox->setText(QString::fromStdString(content));
    layout->addWidget(textBox);

    QPushButton *closeBtn = new QPushButton("Close");
    layout->addWidget(closeBtn);
    connect(closeBtn, &QPushButton::clicked, dialog, &QDialog::accept);

    dialog->exec();
}

// ══════════════════════════════════════════════════════════════
// TAB 6: My Bookings
// ══════════════════════════════════════════════════════════════
QWidget* MainWindow::setupBookingsTab()
{
    QWidget *page = new QWidget;
    QVBoxLayout *outer = new QVBoxLayout(page);

    QScrollArea *scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    QWidget *inner = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(inner);

    // ── Group A: Book a trip ────────────────────────────────────
    QGroupBox *bookingGroup = new QGroupBox("Book a trip");
    QFormLayout *bookingForm = new QFormLayout(bookingGroup);

    bookingAsLabel = new QLabel(currentUserName);
    bookingAsLabel->setStyleSheet("color: #4fb8a2; font-weight: bold;");

    bookingTrekCombo = new QComboBox;
    for (const TrekRoute &t : backend.trekRoutes)
        bookingTrekCombo->addItem(QString::fromStdString(t.name), t.trekId);

    bookingDateEdit = new QDateEdit(QDate::currentDate());
    bookingDateEdit->setCalendarPopup(true);

    bookingPeopleSpin = new QSpinBox;
    bookingPeopleSpin->setRange(1, 20);
    bookingPeopleSpin->setValue(1);

    createBookingBtn = new QPushButton("Confirm Booking");
    bookingResultLabel = new QLabel("");
    bookingResultLabel->setWordWrap(true);

    bookingForm->addRow("Booking as:", bookingAsLabel);
    bookingForm->addRow("Trek:", bookingTrekCombo);
    bookingForm->addRow("Start date:", bookingDateEdit);
    bookingForm->addRow("Number of people:", bookingPeopleSpin);
    bookingForm->addRow(createBookingBtn);
    bookingForm->addRow(bookingResultLabel);

    connect(createBookingBtn, &QPushButton::clicked, this, &MainWindow::onCreateBooking);

    // ── Group B: My bookings ────────────────────────────────────
    QGroupBox *bookingsListGroup = new QGroupBox("My bookings");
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
    assignGuideBtn = new QPushButton("Assign Guide to Selected");

    bookingActionsRow->addWidget(refreshBookingsBtn);
    bookingActionsRow->addWidget(confirmBookingBtn);
    bookingActionsRow->addWidget(cancelBookingBtn);
    bookingActionsRow->addWidget(new QLabel("Available guide:"));
    bookingActionsRow->addWidget(assignGuideCombo);
    bookingActionsRow->addWidget(assignGuideBtn);

    bookingsListLayout->addWidget(bookingsTable);
    bookingsListLayout->addLayout(bookingActionsRow);

    connect(refreshBookingsBtn, &QPushButton::clicked, this, &MainWindow::onRefreshBookings);
    connect(confirmBookingBtn, &QPushButton::clicked, this, &MainWindow::onConfirmBooking);
    connect(cancelBookingBtn, &QPushButton::clicked, this, &MainWindow::onCancelBooking);
    connect(assignGuideBtn, &QPushButton::clicked, this, &MainWindow::onAssignGuide);

    // ── Group C: Guides (reference table) ───────────────────────
    QGroupBox *guidesGroup = new QGroupBox("Our Guides");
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

    // ── Group D: Reviews ─────────────────────────────────────────
    QGroupBox *reviewsGroup = new QGroupBox("Reviews");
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
    reviewAsLabel = new QLabel(currentUserName);
    reviewAsLabel->setStyleSheet("color: #4fb8a2; font-weight: bold;");
    reviewRatingSpin = new QSpinBox;
    reviewRatingSpin->setRange(1, 5);
    reviewRatingSpin->setValue(5);
    reviewCommentEdit = new QLineEdit;
    reviewCommentEdit->setPlaceholderText("Write a short comment...");
    submitReviewBtn = new QPushButton("Submit Review");

    addReviewForm->addRow("Reviewing as:", reviewAsLabel);
    addReviewForm->addRow("Rating:", reviewRatingSpin);
    addReviewForm->addRow("Comment:", reviewCommentEdit);
    addReviewForm->addRow(submitReviewBtn);

    QLabel *reviewHint = new QLabel("Note: you can only review treks you've actually booked.");
    reviewHint->setStyleSheet("color: #888891; font-size: 11px;");

    reviewsLayout->addLayout(reviewTrekRow);
    reviewsLayout->addWidget(reviewsTable);
    reviewsLayout->addLayout(addReviewForm);
    reviewsLayout->addWidget(reviewHint);

    connect(loadReviewsBtn, &QPushButton::clicked, this, &MainWindow::onLoadReviews);
    connect(submitReviewBtn, &QPushButton::clicked, this, &MainWindow::onSubmitReview);

    layout->addWidget(bookingGroup);
    layout->addWidget(bookingsListGroup);
    layout->addWidget(guidesGroup);
    layout->addWidget(reviewsGroup);

    scroll->setWidget(inner);
    outer->addWidget(scroll);

    populateBookingsTable(mysqlManager.fetchBookingDetailsForUser(currentUserId));
    populateGuidesTable(mysqlManager.fetchGuides());
    refreshAvailableGuideCombo();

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

// Only shows guides who aren't currently tied to another active
// booking - this is the actual fix for the double-booking problem.
void MainWindow::refreshAvailableGuideCombo()
{
    assignGuideCombo->clear();
    std::vector<Guide> available = mysqlManager.fetchAvailableGuides();

    if (available.empty()) {
        assignGuideCombo->addItem("No guides currently available", -1);
        assignGuideCombo->setEnabled(false);
        return;
    }

    assignGuideCombo->setEnabled(true);
    for (const Guide &g : available)
        assignGuideCombo->addItem(QString::fromStdString(g.name), g.guideId);
}

void MainWindow::styleTable(QTableWidget *table)
{
    table->setStyleSheet(
        "QTableWidget::item { padding: 8px; }"
        "QHeaderView::section { padding: 8px; font-weight: bold; }"
        );
    table->verticalHeader()->setDefaultSectionSize(34);
    table->setAlternatingRowColors(true);
}


void MainWindow::onCreateBooking()
{
    int trekId = bookingTrekCombo->currentData().toInt();
    QString date = bookingDateEdit->date().toString("yyyy-MM-dd");
    int people = bookingPeopleSpin->value();

    // If the Budget Calculator has already worked out a real total for
    // this exact trek, use that instead of recalculating.
    bool useCalculatedCost = currentTrip.hasCalculatedCost
                             && currentTrip.trek.trekId == trekId;

    pair<int, double> result = useCalculatedCost
                                   ? mysqlManager.createBookingWithCost(currentUserId, trekId, date, people, currentTrip.totalCost)
                                   : mysqlManager.createBooking(currentUserId, trekId, date, people);

    int bookingId = result.first; // Get the new booking ID

    if (bookingId == -1) {
        bookingResultLabel->setStyleSheet("color: #e07a5f;");
        bookingResultLabel->setText("Booking failed - please try again in a moment.");
        QMessageBox::warning(this, "Booking Failed", "Could not create the booking. Is the database reachable?");
    } else {
        bookingResultLabel->setStyleSheet("color: #4fb8a2;");
        bookingResultLabel->setText(
            QString("Booked! Trip cost: %1 NPR").arg(result.second, 0, 'f', 2));

        // ── Fire off the booking email! ────────────────────────
        QString trekName = bookingTrekCombo->currentText();
        mysqlManager.sendBookingConfirmationEmail(currentUserId, trekName, bookingId);
        // ------------------------------------------------------

        populateBookingsTable(mysqlManager.fetchBookingDetailsForUser(currentUserId));
    }
}

void MainWindow::onRefreshBookings()
{
    populateBookingsTable(mysqlManager.fetchBookingDetailsForUser(currentUserId));
    refreshAvailableGuideCombo();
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
        populateBookingsTable(mysqlManager.fetchBookingDetailsForUser(currentUserId));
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

    int choice = QMessageBox::question(this, "Cancel Booking",
                                       QString("Cancel booking #%1? This cannot be undone.").arg(bookingId),
                                       QMessageBox::Yes | QMessageBox::No);

    if (choice != QMessageBox::Yes)
        return;

    bool ok = mysqlManager.cancelBooking(bookingId);
    if (ok) {
        populateBookingsTable(mysqlManager.fetchBookingDetailsForUser(currentUserId));
        refreshAvailableGuideCombo(); // cancelling frees up any guide that was on this booking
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

    int guideId = assignGuideCombo->currentData().toInt();
    if (guideId < 0) {
        QMessageBox::information(this, "No Guides Available", "There are no free guides to assign right now.");
        return;
    }

    int bookingId = bookingsTable->item(row, 0)->text().toInt();

    QString message;
    bool ok = mysqlManager.assignGuide(bookingId, guideId, message);

    if (ok) {
        populateBookingsTable(mysqlManager.fetchBookingDetailsForUser(currentUserId));
        refreshAvailableGuideCombo(); // that guide is no longer free
        QMessageBox::information(this, "Guide Assigned", message);
    } else {
        // This is the guide-locking rule in action - e.g. the guide
        // just got taken by someone else's booking in the meantime.
        QMessageBox::warning(this, "Could Not Assign Guide", message);
        refreshAvailableGuideCombo();
    }
}

void MainWindow::onLoadReviews()
{
    int trekId = reviewsTrekCombo->currentData().toInt();
    populateReviewsTable(mysqlManager.fetchReviews(trekId));
}

void MainWindow::onSubmitReview()
{
    int trekId = reviewsTrekCombo->currentData().toInt();
    int rating = reviewRatingSpin->value();
    QString comment = reviewCommentEdit->text();

    QString errorMessage;
    bool ok = mysqlManager.addReview(currentUserId, trekId, rating, comment, errorMessage);

    if (ok) {
        QMessageBox::information(this, "Review Added", "Review submitted successfully.");
        populateReviewsTable(mysqlManager.fetchReviews(trekId));
        reviewCommentEdit->clear();
    } else {
        QMessageBox::warning(this, "Review Blocked", errorMessage);
    }
}