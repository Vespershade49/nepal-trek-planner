#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <fstream>
#include <sstream>
using namespace std;

// Handles saving and loading user itineraries to/from a text file.
// This keeps all file I/O logic out of the UI (frontend) code.
class FileManager {
private:
    string filename = "itineraries.txt";

public:
    // Appends one itinerary (with a label) to the file
    bool saveItinerary(string itineraryText, string timestamp) {
        ofstream file(filename, ios::app);
        if (!file.is_open())
            return false;

        file << "===== Saved on " << timestamp << " =====\n";
        file << itineraryText << "\n\n";
        file.close();
        return true;
    }

    // Reads and returns everything saved so far.
    // Returns an empty string if the file doesn't exist yet.
    string loadItineraries() {
        ifstream file(filename);
        if (!file.is_open())
            return "";

        stringstream buffer;
        buffer << file.rdbuf();
        file.close();
        return buffer.str();
    }
};

#endif // FILEMANAGER_H