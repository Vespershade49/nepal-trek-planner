#ifndef DATA_H
#define DATA_H

#include "backend.h"
#include "mysqlmanager.h"

// Pull data directly from MySQL instead of hardcoding entries
void loadAllData(Backend& backend) {
    MySqlManager dbManager;

    // Fetch and populate dynamic trek routes from your schema
    std::vector<TrekRoute> liveTreks = dbManager.fetchTrekRoutes();
    for (const auto& route : liveTreks) {
        backend.addTrekRoute(route);
    }

    // Fetch and populate tourist spots from your schema
    std::vector<TouristSpot> liveSpots = dbManager.fetchTouristSpots();
    for (const auto& spot : liveSpots) {
        backend.addTouristSpot(spot);
    }

    // Keep memory fallback for CLI local structural constants if needed
    backend.addEmergencyInfo(EmergencyInfo(
        "Kathmandu", "Nepal Police", "100",
        "Tribhuvan University Teaching Hospital", "Low Risk"
        ));
    backend.addEmergencyInfo(EmergencyInfo(
        "Everest Region", "Himalayan Rescue Association", "01-4440292",
        "Pheriche Aid Post (4240m)", "High risk above 3500m."
        ));
}

#endif // DATA_H

