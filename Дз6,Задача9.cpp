#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>

using namespace std;

class Aircraft {
public:
    double mass;
    double wingArea;
    double Cx;
    double Cy;
    double maxThrust;            // кгс
    double specificConsumption;  // кг/(кгс*ч)

    Aircraft() {
        mass = 0.0;
        wingArea = 0.0;
        Cx = 0.0;
        Cy = 0.0;
        maxThrust = 0.0;
        specificConsumption = 0.0;
    }

    // Формат файла: ключ=значение, строки с # - комментарии
    bool loadFromFile(const string& filename) {
        ifstream in_file(filename);
        if (!in_file) {
            cerr << "Ошибка: не удалось открыть " << filename << endl;
            return false;
        }

        string row;
        int line_num = 0;
        while (getline(in_file, row)) {
            ++line_num;
            while (row.size() > 0 && (row[row.size() - 1] == '\r' || row[row.size() - 1] == ' ')) {
                row.erase(row.size() - 1);
            }
            if (row.empty() || row[0] == '#') {
                continue;
            }

            size_t sep_pos = row.find('=');
            if (sep_pos == string::npos) {
                cerr << "Строка " << line_num << ": нет знака '='" << endl;
                continue;
            }

            string param_name = row.substr(0, sep_pos);
            string param_val = row.substr(sep_pos + 1);

            try {
                double parsed_val = stod(param_val);
                if (param_name == "mass") {
                    mass = parsed_val;
                } else if (param_name == "wing_area") {
                    wingArea = parsed_val;
                } else if (param_name == "Cx") {
                    Cx = parsed_val;
                } else if (param_name == "Cy") {
                    Cy = parsed_val;
                } else if (param_name == "max_thrust") {
                    maxThrust = parsed_val;
                } else if (param_name == "specific_consumption") {
                    specificConsumption = parsed_val;
                } else {
                    cerr << "Строка " << line_num << ": неизвестный параметр " << param_name << endl;
                }
            } catch (...) {
                cerr << "Строка " << line_num << ": неверное значение параметра " << param_name << endl;
            }
        }
        in_file.close();
        return true;
    }

    void print() const {
        cout << "Масса: " << mass << " кг" << endl;
        cout << "Площадь крыла: " << wingArea << " м^2" << endl;
        cout << "Cx = " << Cx << ", Cy = " << Cy << endl;
        cout << "Максимальная тяга: " << maxThrust << " кгс" << endl;
        cout << "Удельный расход: " << specificConsumption << " кг/(кгс*ч)" << endl;
    }
};

class Environment {
private:
    vector<double> alt_table;
    vector<double> rho_table;
    vector<double> press_table;

    double interpolate(double h, const vector<double>& y) const {
        if (h <= alt_table[0]) {
            return y[0];
        }
        size_t last = alt_table.size() - 1;
        if (h >= alt_table[last]) {
            return y[last];
        }
        for (size_t i = 0; i < last; ++i) {
            if (h >= alt_table[i] && h <= alt_table[i + 1]) {
                double ratio = (h - alt_table[i]) / (alt_table[i + 1] - alt_table[i]);
                return y[i] + ratio * (y[i + 1] - y[i]);
            }
        }
        return y[last];
    }

public:
    // CSV с заголовком altitude,density,pressure
    bool loadAtmosphereTable(const string& filename) {
        ifstream in_file(filename);
        if (!in_file) {
            cerr << "Ошибка: не удалось открыть " << filename << endl;
            return false;
        }
        string row;
        getline(in_file, row); // пропускаем заголовок

        alt_table.clear();
        rho_table.clear();
        press_table.clear();

        while (getline(in_file, row)) {
            if (row.empty()) {
                continue;
            }
            istringstream stream(row);
            string token;
            if (getline(stream, token, ',')) alt_table.push_back(stod(token));
            if (getline(stream, token, ',')) rho_table.push_back(stod(token));
            if (getline(stream, token, ',')) press_table.push_back(stod(token));
        }
        in_file.close();
        return alt_table.size() >= 2;
    }

    double getDensity(double altitude) const {
        return interpolate(altitude, rho_table);
    }

    double getPressure(double altitude) const {
        return interpolate(altitude, press_table);
    }

    size_t size() const {
        return alt_table.size();
    }
};

int main() {
    Aircraft ac;
    if (!ac.loadFromFile("aircraft_params.txt")) {
        return 1;
    }
    cout << "=== Параметры ЛА из aircraft_params.txt ===" << endl;
    ac.print();

    Environment env;
    if (!env.loadAtmosphereTable("atmosphere.csv")) {
        return 1;
    }
    cout << "\n=== Атмосфера из atmosphere.csv (" << env.size() << " строки) ===" << endl;
    cout << fixed << setprecision(4);

    double test_heights[] = {0.0, 500.0, 1000.0, 1500.0, 2000.0};
    for (int i = 0; i < 5; ++i) {
        double h = test_heights[i];
        cout << "H = " << setw(6) << setprecision(0) << h << " м: rho = " << setprecision(4)
             << env.getDensity(h) << " кг/м^3, p = " << setprecision(0) << env.getPressure(h) << " Па" << endl;
    }

    return 0;
}
