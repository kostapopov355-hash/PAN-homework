#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <iomanip>

using namespace std;

struct TrajectoryPoint {
    double x;
    double y;
    double z;
    double speed;
    double time;
};

class TrajectoryLogger {
private:
    string file_name;
    vector<TrajectoryPoint> data;

public:
    TrajectoryLogger(const string& filename) {
        this->file_name = filename;
    }

    void addPoint(double x, double y, double z, double speed, double time) {
        TrajectoryPoint pt;
        pt.x = x;
        pt.y = y;
        pt.z = z;
        pt.speed = speed;
        pt.time = time;
        data.push_back(pt);
    }

    bool saveToCSV() {
        ofstream out(file_name);
        if (!out) {
            cerr << "Ошибка открытия файла " << file_name << " для записи" << endl;
            return false;
        }
        out << fixed << setprecision(1);
        out << "time,x,y,z,speed\n";
        for (size_t i = 0; i < data.size(); ++i) {
            out << data[i].time << "," 
                << data[i].x << "," 
                << data[i].y << "," 
                << data[i].z << "," 
                << data[i].speed << "\n";
        }
        out.close();
        return out.good();
    }

    bool loadFromCSV() {
        ifstream in(file_name);
        if (!in) {
            cerr << "Ошибка открытия файла " << file_name << " для чтения" << endl;
            return false;
        }
        data.clear();
        string row;
        getline(in, row); // пропускаем заголовок
        while (getline(in, row)) {
            if (row.empty()) {
                continue;
            }
            istringstream iss(row);
            string token;
            TrajectoryPoint pt;
            
            if (getline(iss, token, ',')) pt.time = stod(token);
            if (getline(iss, token, ',')) pt.x = stod(token);
            if (getline(iss, token, ',')) pt.y = stod(token);
            if (getline(iss, token, ',')) pt.z = stod(token);
            if (getline(iss, token, ',')) pt.speed = stod(token);
            
            data.push_back(pt);
        }
        in.close();
        return true;
    }

    double calculateTotalDistance() {
        double dist = 0.0;
        for (size_t i = 0; i + 1 < data.size(); ++i) {
            double delta_x = data[i + 1].x - data[i].x;
            double delta_y = data[i + 1].y - data[i].y;
            double delta_z = data[i + 1].z - data[i].z;
            dist += sqrt(pow(delta_x, 2) + pow(delta_y, 2) + pow(delta_z, 2));
        }
        return dist;
    }

    double findMaxSpeed() {
        double max_v = 0.0;
        for (size_t i = 0; i < data.size(); ++i) {
            if (data[i].speed > max_v) {
                max_v = data[i].speed;
            }
        }
        return max_v;
    }

    void printStatistics() {
        cout << fixed << setprecision(2);
        cout << "Точек траектории: " << data.size() << endl;
        if (data.size() == 0) {
            return;
        }
        double total_time = data[data.size() - 1].time - data[0].time;
        cout << "Время полета: " << total_time << " с" << endl;
        cout << "Пройденное расстояние: " << calculateTotalDistance() << " м" << endl;
        cout << "Максимальная скорость: " << findMaxSpeed() << " м/с" << endl;
    }
};

int main() {
    TrajectoryLogger logger("trajectory.csv");
    logger.addPoint(10.5, 20.3, 100.0, 25.0, 0.0);
    logger.addPoint(15.2, 25.1, 105.0, 27.5, 1.5);
    logger.addPoint(20.8, 30.7, 110.0, 30.0, 3.0);

    if (logger.saveToCSV()) {
        cout << "Траектория записана в trajectory.csv" << endl;
    }

    // проверка: читаем файл заново в новый объект
    TrajectoryLogger reader("trajectory.csv");
    if (reader.loadFromCSV()) {
        cout << "Траектория прочитана из trajectory.csv" << endl;
        reader.printStatistics();
    }
    return 0;
}
