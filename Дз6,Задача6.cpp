#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

class TelemetryFilter {
private:
    vector<string> columns;
    vector<vector<string>> rows;
    size_t total_loaded;
    size_t total_removed;

    static string trim(const string& s) {
        size_t start = 0;
        while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r')) {
            ++start;
        }
        if (start == s.size()) {
            return "";
        }
        size_t end = s.size() - 1;
        while (end > start && (s[end] == ' ' || s[end] == '\t' || s[end] == '\r')) {
            --end;
        }
        return s.substr(start, end - start + 1);
    }

    static vector<string> split(const string& line) {
        vector<string> items;
        istringstream stream(line);
        string token;
        while (getline(stream, token, ',')) {
            items.push_back(trim(token));
        }
        return items;
    }

public:
    TelemetryFilter() {
        total_loaded = 0;
        total_removed = 0;
    }

    bool loadFromCSV(const string& filename) {
        ifstream in_file(filename);
        if (!in_file) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return false;
        }
        string line;
        if (getline(in_file, line)) {
            columns = split(line);
        }
        rows.clear();
        while (getline(in_file, line)) {
            size_t pos = line.find("//");
            if (pos != string::npos) {
                line.erase(pos);
            }
            line = trim(line);
            if (line.empty()) {
                continue;
            }
            rows.push_back(split(line));
        }
        in_file.close();
        total_loaded = rows.size();
        return true;
    }

    void filterData() {
        vector<vector<string>> valid_rows;
        total_removed = 0;

        for (size_t i = 0; i < rows.size(); ++i) {
            const vector<string>& current = rows[i];
            if (current.size() < 5) {
                ++total_removed;
                continue;
            }

            bool keep = true;
            try {
                double alt = stod(current[1]);
                double spd = stod(current[2]);

                if (alt < 0.0 || alt > 20000.0) {
                    cout << "Удалена запись t=" << current[0] << ": некорректная высота " << alt << endl;
                    keep = false;
                } else if (spd < 0.0 || spd > 500.0) {
                    cout << "Удалена запись t=" << current[0] << ": некорректная скорость " << spd << endl;
                    keep = false;
                }
            } catch (...) {
                cout << "Удалена запись t=" << current[0] << ": нечисловые данные" << endl;
                keep = false;
            }

            if (keep) {
                valid_rows.push_back(current);
            } else {
                ++total_removed;
            }
        }
        rows = valid_rows;
    }

    bool saveToCSV(const string& filename) {
        ofstream out_file(filename);
        if (!out_file) {
            return false;
        }
        for (size_t i = 0; i < columns.size(); ++i) {
            out_file << columns[i];
            if (i + 1 < columns.size()) {
                out_file << ",";
            }
        }
        out_file << "\n";

        for (size_t r = 0; r < rows.size(); ++r) {
            for (size_t c = 0; c < rows[r].size(); ++c) {
                out_file << rows[r][c];
                if (c + 1 < rows[r].size()) {
                    out_file << ",";
                }
            }
            out_file << "\n";
        }
        out_file.close();
        return out_file.good();
    }

    void printFilteredStats() {
        cout << "Загружено записей: " << total_loaded << endl;
        cout << "Удалено некорректных: " << total_removed << endl;
        cout << "Осталось корректных: " << rows.size() << endl;
    }
};

int main() {
    TelemetryFilter filter;
    if (!filter.loadFromCSV("telemetry.csv")) {
        return 1;
    }
    filter.filterData();
    filter.printFilteredStats();
    if (filter.saveToCSV("telemetry_filtered.csv")) {
        cout << "Отфильтрованные данные записаны в telemetry_filtered.csv" << endl;
    }
    return 0;
}
