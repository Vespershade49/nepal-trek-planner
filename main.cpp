#include "backend.h"
#include "data.h"
#include <iostream>

int main() {
    Backend backend;
    loadAllData(backend);

    // Test 1: print all spots
    for (TouristSpot spot : backend.touristSpots)
        cout << spot.name << " - " << spot.location << endl;

    // Test 2: search
    auto results = backend.searchSpotsByName("Pokhara");
    cout << "Search results: " << results.size() << endl;

    // Test 3: recommend trek
    UserProfile user(1, "Test", "Beginner", 5, 30000.0);
    auto treks = backend.recommendRoutes(user);
    cout << "Recommended treks: " << treks.size() << endl;

    return 0;
}