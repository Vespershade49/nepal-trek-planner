#include "mainwindow.h"
#include "data.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QStringList>
#include <QDateTime>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Nepal Tourism & Trek Planner");
    resize(950, 650);

    // Load all tourist spots, trek routes, and emergency info into the backend
    loadAllData(backend);
    // routeOptimizer already builds its graph in its own constructor

    tabs = new QTabWidget(this);
    tabs->addTab(setupSpotsTab(),     "Explore Tourist Spots");
    tabs->addTab(setupTrekTab(),      "Plan a Trek");
    tabs->addTab(setupBudgetTab(),    "Budget Calculator");
    tabs->addTab(setupRouteTab(),     "Route Optimizer");
    tabs->addTab(setupEmergencyTab(), "Emergency Info");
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
    if (budgetResultText->toPlainText().isEmpty()) {
        QMessageBox::warning(this, "Nothing to Save",
                             "Calculate a budget first, then save it.");
        return;
    }

    string text = budgetResultText->toPlainText().toStdString();
    string timestamp = QDateTime::currentDateTime()
                           .toString("yyyy-MM-dd hh:mm:ss").toStdString();

    bool ok = backend.saveItinerary(text, timestamp);

    if (ok)
        QMessageBox::information(this, "Saved", "Itinerary saved to itineraries.txt");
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

    QMessageBox::information(this, "Saved Itineraries", QString::fromStdString(content));
}
