#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include <filesystem>

using namespace std;

struct TrajectoryPoint {
    double time;      // с
    double velocity;  // м/с
    double altitude;  // м
    double distance;  // м
    double fuel;      // кг
};

class Trajectory {
private:
    vector<TrajectoryPoint> data;

public:
    void addPoint(const TrajectoryPoint& p) {
        data.push_back(p);
    }

    bool saveToCSV(const string& filename) {
        ofstream out_file(filename);
        if (!out_file) {
            cerr << "Ошибка: не удалось создать " << filename << endl;
            return false;
        }
        out_file << "time,velocity,altitude,distance,fuel\n";
        for (size_t i = 0; i < data.size(); ++i) {
            out_file << data[i].time << ","
                     << data[i].velocity << ","
                     << data[i].altitude << ","
                     << data[i].distance << ","
                     << data[i].fuel << "\n";
        }
        out_file.close();
        return out_file.good();
    }

    // Скрипт gnuplot строит H(t), V(t), H(L) и расход топлива по CSV-файлу.
    // Запуск: gnuplot -persist plot.gp (из папки results)
    void generatePlotScript(const string& filename, const string& csvName = "trajectory.csv") {
        ofstream script_file(filename);
        if (!script_file) {
            return;
        }
        script_file << "set encoding utf8\n"
                    << "set datafile separator ','\n"
                    << "set grid\n"
                    << "set multiplot layout 2,2 title 'Траектория ЛА'\n"
                    << "set title 'Высота от времени'; set xlabel 't, c'; set ylabel 'H, м'\n"
                    << "plot '" << csvName << "' using 1:3 with linespoints lw 2 notitle\n"
                    << "set title 'Скорость от времени'; set xlabel 't, c'; set ylabel 'V, м/с'\n"
                    << "plot '" << csvName << "' using 1:2 with linespoints lw 2 notitle\n"
                    << "set title 'Высота от дальности'; set xlabel 'L, м'; set ylabel 'H, м'\n"
                    << "plot '" << csvName << "' using 4:3 with linespoints lw 2 notitle\n"
                    << "set title 'Расход топлива'; set xlabel 't, c'; set ylabel 'Gт, кг'\n"
                    << "plot '" << csvName << "' using 1:5 with linespoints lw 2 notitle\n"
                    << "unset multiplot\n";
        script_file.close();
    }

    // Средняя скорость = пройденная дальность / время полета
    void saveReport(const string& filename) {
        ofstream rep_file(filename);
        if (!rep_file || data.size() == 0) {
            return;
        }
        TrajectoryPoint start_pt = data[0];
        TrajectoryPoint end_pt = data[data.size() - 1];

        double duration = end_pt.time - start_pt.time;
        double fuel_spent = end_pt.fuel - start_pt.fuel;
        double mean_speed = 0.0;
        if (duration > 0.0) {
            mean_speed = (end_pt.distance - start_pt.distance) / duration;
        }

        rep_file << fixed << setprecision(1);
        rep_file << "Total flight time: " << duration << " s\n";
        rep_file << "Total fuel consumed: " << setprecision(2) << fuel_spent << " kg\n";
        rep_file << "Average velocity: " << setprecision(1) << mean_speed << " m/s\n";
        rep_file.close();
    }
};

void printFile(const string& name) {
    cout << "--- " << name << " ---" << endl;
    ifstream in_file(name);
    string row;
    while (getline(in_file, row)) {
        cout << row << endl;
    }
    in_file.close();
}

int main() {
    Trajectory traj;
    TrajectoryPoint p1 = {0.0, 250.0, 1000.0, 0.0, 0.0};
    TrajectoryPoint p2 = {1.0, 255.3, 1050.2, 252.5, 2.47};
    TrajectoryPoint p3 = {2.0, 260.7, 1101.8, 508.3, 4.92};

    traj.addPoint(p1);
    traj.addPoint(p2);
    traj.addPoint(p3);

    filesystem::create_directories("results");
    traj.saveToCSV("results/trajectory.csv");
    traj.generatePlotScript("results/plot.gp");
    traj.saveReport("results/report.txt");

    printFile("results/trajectory.csv");
    printFile("results/report.txt");
    printFile("results/plot.gp");
    return 0;
}
