#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>

using namespace std;

struct TelemetryData {
    double time;
    double altitude;
    double speed;
    double heading;
    double fuel;
};

class TelemetryLogger {
private:
    string base_name;
    int current_idx;
    size_t limit_per_file;
    size_t written_count;
    ofstream out_stream;
    vector<string> created_files;

    string makeFilename(int index) const {
        string num = to_string(index);
        while (num.length() < 3) {
            num = "0" + num;
        }
        return base_name + "_" + num + ".bin";
    }

    void openNewFile() {
        if (out_stream.is_open()) {
            out_stream.close();
        }
        ++current_idx;
        string path = makeFilename(current_idx);
        out_stream.open(path, ios::binary | ios::trunc);
        written_count = 0;
        created_files.push_back(path);
    }

public:
    TelemetryLogger(const string& prefix = "telemetry", size_t maxRecords = 1000) {
        base_name = prefix;
        current_idx = 0;
        limit_per_file = maxRecords;
        written_count = 0;
        openNewFile();
    }

    ~TelemetryLogger() {
        if (out_stream.is_open()) {
            out_stream.close();
        }
    }

    bool logData(double time, double altitude, double speed, double heading, double fuel) {
        rotateFileIfNeeded();
        TelemetryData record;
        record.time = time;
        record.altitude = altitude;
        record.speed = speed;
        record.heading = heading;
        record.fuel = fuel;

        out_stream.write((const char*)&record, sizeof(TelemetryData));
        out_stream.flush();

        if (out_stream.fail()) {
            cerr << "Ошибка записи телеметрии" << endl;
            return false;
        }
        ++written_count;
        return true;
    }

    void rotateFileIfNeeded() {
        if (written_count >= limit_per_file) {
            openNewFile();
        }
    }

    vector<TelemetryData> readLogFile(const string& filename) {
        vector<TelemetryData> records;
        ifstream in_stream(filename, ios::binary);
        if (!in_stream.is_open()) {
            cerr << "Ошибка открытия файла " << filename << endl;
            return records;
        }
        TelemetryData item;
        while (in_stream.read((char*)&item, sizeof(TelemetryData))) {
            records.push_back(item);
        }
        in_stream.close();
        return records;
    }

    void printLogSummary() {
        cout << fixed << setprecision(1);
        for (size_t i = 0; i < created_files.size(); ++i) {
            vector<TelemetryData> records = readLogFile(created_files[i]);
            cout << "Файл " << created_files[i] << ": " << records.size() << " записей ("
                 << records.size() * sizeof(TelemetryData) << " байт)" << endl;

            for (size_t j = 0; j < records.size(); ++j) {
                cout << "  Time: " << records[j].time 
                     << ", Altitude: " << records[j].altitude 
                     << ", Speed: " << records[j].speed
                     << ", Heading: " << records[j].heading 
                     << ", Fuel: " << records[j].fuel << endl;
            }

            if (records.size() > 0) {
                double alt_diff = records[records.size() - 1].altitude - records[0].altitude;
                double fuel_used = records[0].fuel - records[records.size() - 1].fuel;
                cout << "  Набор высоты: " << alt_diff
                     << " м, израсходовано топлива: " << fuel_used << endl;
            }
        }
    }
};

int main() {
    {
        TelemetryLogger logger("telemetry");
        logger.logData(0.0, 100.0, 25.0, 45.0, 80.0);
        logger.logData(1.0, 105.0, 27.0, 46.0, 79.5);
        logger.logData(2.0, 110.0, 29.0, 47.0, 79.0);
        cout << "=== Запись в один файл ===" << endl;
        logger.printLogSummary();
    }

    {
        // проверка ротации: не больше 2 записей в файле
        TelemetryLogger logger("telemetry_rot", 2);
        logger.logData(0.0, 100.0, 25.0, 45.0, 80.0);
        logger.logData(1.0, 105.0, 27.0, 46.0, 79.5);
        logger.logData(2.0, 110.0, 29.0, 47.0, 79.0);
        cout << "\n=== Ротация файлов (2 записи на файл) ===" << endl;
        logger.printLogSummary();
    }
    return 0;
}
