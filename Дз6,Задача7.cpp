#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <iomanip>

using namespace std;

class WaypointSorter {
private:
    struct Waypoint {
        int id;
        double x;
        double y;
        double z;
        string name;
        double distance;
    };
    vector<Waypoint> points;

public:
    bool loadWaypoints(const string& filename) {
        ifstream in_file(filename);
        if (!in_file) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return false;
        }
        points.clear();
        string row;
        while (getline(in_file, row)) {
            if (row.empty()) {
                continue;
            }
            istringstream stream(row);
            string token;
            Waypoint item;

            if (getline(stream, token, ',')) item.id = stoi(token);
            if (getline(stream, token, ',')) item.x = stod(token);
            if (getline(stream, token, ',')) item.y = stod(token);
            if (getline(stream, token, ',')) item.z = stod(token);
            getline(stream, item.name);

            while (item.name.size() > 0 && 
                  (item.name[item.name.size() - 1] == ' ' || item.name[item.name.size() - 1] == '\r')) {
                item.name.erase(item.name.size() - 1);
            }
            item.distance = 0.0;
            points.push_back(item);
        }
        in_file.close();
        return true;
    }

    void calculateDistances(double current_x, double current_y, double current_z) {
        for (size_t i = 0; i < points.size(); ++i) {
            double diff_x = points[i].x - current_x;
            double diff_y = points[i].y - current_y;
            double diff_z = points[i].z - current_z;
            points[i].distance = sqrt(pow(diff_x, 2) + pow(diff_y, 2) + pow(diff_z, 2));
        }
    }

    void sortByDistance() {
        for (size_t i = 0; i + 1 < points.size(); ++i) {
            size_t min_idx = i;
            for (size_t j = i + 1; j < points.size(); ++j) {
                if (points[j].distance < points[min_idx].distance) {
                    min_idx = j;
                }
            }
            if (min_idx != i) {
                Waypoint temp = points[i];
                points[i] = points[min_idx];
                points[min_idx] = temp;
            }
        }
    }

    void saveSortedWaypoints(const string& filename) {
        ofstream out_file(filename);
        if (!out_file) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return;
        }
        out_file << fixed << setprecision(1);
        out_file << "id,x,y,z,name,distance\n";
        for (size_t i = 0; i < points.size(); ++i) {
            out_file << points[i].id << ","
                     << points[i].x << ","
                     << points[i].y << ","
                     << points[i].z << ","
                     << points[i].name << ","
                     << points[i].distance << "\n";
        }
        out_file.close();
    }

    void print() const {
        cout << fixed << setprecision(1);
        for (size_t i = 0; i < points.size(); ++i) {
            cout << points[i].id << ". " << points[i].name 
                 << " (" << points[i].x << ", " << points[i].y << ", " << points[i].z
                 << ") - " << points[i].distance << " м" << endl;
        }
    }
};

int main() {
    WaypointSorter sorter;
    if (!sorter.loadWaypoints("waypoints.txt")) {
        return 1;
    }

    sorter.calculateDistances(800, 600, 1800);
    sorter.sortByDistance();

    cout << "Точки маршрута по удалению от ЛА (800, 600, 1800):" << endl;
    sorter.print();
    sorter.saveSortedWaypoints("waypoints_sorted.csv");
    cout << "Результат записан в waypoints_sorted.csv" << endl;
    return 0;
}
