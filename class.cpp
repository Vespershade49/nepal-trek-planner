#include <iostream>
#include <vector>
#include <map>
#include <string>
using namespace std;

// OOP Class for tourist places
class TouristSpot {
public:
    int spotId;
    string name;
    string location;
    string category;
    string bestTime;
    double entryFee;
    string description;
};

// OOP Class for trekking routes
class TrekRoute {
public:
    int trekId;
    string name;
    int daysRequired;
    string difficulty;
    double maxAltitude;
    double estimatedCost;
    string bestSeason;
    bool permitRequired;

    // vector used to store multiple checkpoints
    vector<string> checkpoints;
};

// OOP Class for user travel preference
class UserProfile {
public:
    int userId;
    string name;
    string fitnessLevel;
    int availableDays;
    double budget;
};

// OOP Class for emergency information
class EmergencyInfo {
public:
    string region;
    string contactName;
    string phoneNumber;
};

// Main class using vector and map
class AgrimPart {
public:
    // vector stores multiple objects
    vector<TouristSpot> touristSpots;
    vector<TrekRoute> trekRoutes;

    // map groups tourist spots by category
    map<string, vector<TouristSpot>> spotsByCategory;

    // map stores emergency info by region
    map<string, EmergencyInfo> emergencyByRegion;

    void addTouristSpot(TouristSpot spot) {
        touristSpots.push_back(spot);
        spotsByCategory[spot.category].push_back(spot);
    }

    void addTrekRoute(TrekRoute route) {
        trekRoutes.push_back(route);
    }

    void addEmergencyInfo(EmergencyInfo info) {
        emergencyByRegion[info.region] = info;
    }

    vector<TouristSpot> getSpotsByCategory(string category) {
        return spotsByCategory[category];
    }

    vector<TrekRoute> recommendRoutes(UserProfile user) {
        vector<TrekRoute> recommended;

        for (TrekRoute route : trekRoutes) {
            if (route.daysRequired <= user.availableDays &&
                route.estimatedCost <= user.budget &&
                route.difficulty == user.fitnessLevel) {
                recommended.push_back(route);
            }
        }

        return recommended;
    }
};
