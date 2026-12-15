#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <iomanip>

using namespace std;

struct Waypoint {
    int id;
    double x;
    double y;
    double z;
    double speed;
    string desc;
};

class WaypointManager {
private:
    vector<Waypoint> points_list;
    string file_path;
    size_t active_idx;
    double radius_limit;

    static double distance(const Waypoint& a, double x, double y, double z) {
        double dx = a.x - x;
        double dy = a.y - y;
        double dz = a.z - z;
        return sqrt(pow(dx, 2) + pow(dy, 2) + pow(dz, 2));
    }

public:
    WaypointManager(const string& filename = "waypoints.txt", double reachRadius = 5.0) {
        file_path = filename;
        active_idx = 0;
        radius_limit = reachRadius;
    }

    void addWaypoint(int id, double x, double y, double z, double speed, const string& desc) {
        Waypoint pt;
        pt.id = id;
        pt.x = x;
        pt.y = y;
        pt.z = z;
        pt.speed = speed;
        pt.desc = desc;
        points_list.push_back(pt);
    }

    bool saveRoute() {
        ofstream out_file(file_path);
        if (!out_file) {
            return false;
        }
        out_file << fixed << setprecision(1);
        for (size_t i = 0; i < points_list.size(); ++i) {
            out_file << points_list[i].id << ","
                     << points_list[i].x << ","
                     << points_list[i].y << ","
                     << points_list[i].z << ","
                     << points_list[i].speed << ","
                     << points_list[i].desc << "\n";
        }
        out_file.close();
        return out_file.good();
    }

    bool loadRoute() {
        ifstream in_file(file_path);
        if (!in_file) {
            cerr << "Ошибка открытия файла " << file_path << endl;
            return false;
        }
        points_list.clear();
        active_idx = 0;
        string row;
        while (getline(in_file, row)) {
            if (row.empty()) {
                continue;
            }
            istringstream stream(row);
            string part;
            Waypoint pt;

            if (getline(stream, part, ',')) pt.id = stoi(part);
            if (getline(stream, part, ',')) pt.x = stod(part);
            if (getline(stream, part, ',')) pt.y = stod(part);
            if (getline(stream, part, ',')) pt.z = stod(part);
            if (getline(stream, part, ',')) pt.speed = stod(part);
            getline(stream, pt.desc);

            if (pt.desc.size() > 0 && pt.desc[pt.desc.size() - 1] == '\r') {
                pt.desc.erase(pt.desc.size() - 1);
            }
            points_list.push_back(pt);
        }
        in_file.close();
        return true;
    }

    double calculateTotalDistance() {
        double sum_dist = 0.0;
        for (size_t i = 0; i + 1 < points_list.size(); ++i) {
            sum_dist += distance(points_list[i + 1], points_list[i].x, points_list[i].y, points_list[i].z);
        }
        return sum_dist;
    }

    size_t size() const {
        return points_list.size();
    }

    Waypoint getCurrentWaypoint() {
        return points_list[active_idx];
    }

    Waypoint getNextWaypoint() {
        size_t next_idx = active_idx + 1;
        if (next_idx < points_list.size()) {
            return points_list[next_idx];
        }
        return points_list[points_list.size() - 1];
    }

    // если ЛА в радиусе reachRadius от следующей точки - переходим к ней
    bool checkWaypointReached(double x, double y, double z) {
        size_t next_idx = active_idx + 1;
        if (next_idx >= points_list.size()) {
            return false;
        }
        double dist_to_next = distance(points_list[next_idx], x, y, z);
        if (dist_to_next <= radius_limit) {
            ++active_idx;
            return true;
        }
        return false;
    }
};

void printPoint(const string& title, const Waypoint& w) {
    cout << title << w.desc << " (" << w.x << ", " << w.y << ", " << w.z << ")" << endl;
}

int main() {
    WaypointManager manager("waypoints.txt");
    if (!manager.loadRoute()) {
        return 1;
    }

    cout << fixed << setprecision(1);
    cout << "Маршрут загружен: " << manager.size() << " точек" << endl;
    cout << "Общее расстояние: " << manager.calculateTotalDistance() << " метров" << endl;
    printPoint("Текущая точка: ", manager.getCurrentWaypoint());
    printPoint("Следующая точка: ", manager.getNextWaypoint());

    cout << "\nЛА в точке (99.0, 49.0, 148.0)" << endl;
    if (manager.checkWaypointReached(99.0, 49.0, 148.0)) {
        cout << "Точка достигнута" << endl;
    }
    printPoint("Текущая точка: ", manager.getCurrentWaypoint());
    printPoint("Следующая точка: ", manager.getNextWaypoint());
    return 0;
}
