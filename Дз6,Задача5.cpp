#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <iomanip>
#include <sstream>

using namespace std;

struct Rule {
    double min;
    double max;
};

class DataValidator {
private:
    map<string, Rule> bounds_map;
    vector<string> log_entries;
    int total_count;
    int valid_count;

    // проверка одного значения по правилу; текст ошибки пишется в msg
    bool checkValue(const string& field, const string& title, double value, string& msg) {
        if (bounds_map.count(field) == 0) {
            return true;
        }
        Rule current_rule = bounds_map[field];
        ostringstream stream;
        stream << fixed << setprecision(1);

        if (value > current_rule.max) {
            stream << title << " " << value << " превышает максимум " << current_rule.max;
            msg = stream.str();
            return false;
        } else if (value < current_rule.min) {
            stream << title << " " << value << " меньше минимума " << current_rule.min;
            msg = stream.str();
            return false;
        }
        return true;
    }

    void addResult(const string& name, bool ok, const string& msg) {
        ++total_count;
        if (ok) {
            ++valid_count;
            log_entries.push_back(name + ": OK");
        } else {
            log_entries.push_back(name + ": ОШИБКА - " + msg);
        }
    }

public:
    DataValidator() {
        total_count = 0;
        valid_count = 0;
    }

    void addValidationRule(const string& field, double min, double max) {
        Rule r;
        r.min = min;
        r.max = max;
        bounds_map[field] = r;
    }

    bool validateCoordinates(double x, double y, double z) {
        string error_text;
        bool is_valid = true;

        if (!checkValue("x", "координата x", x, error_text)) {
            is_valid = false;
        } else if (!checkValue("y", "координата y", y, error_text)) {
            is_valid = false;
        } else if (!checkValue("z", "высота", z, error_text)) {
            is_valid = false;
        }

        addResult("Координаты", is_valid, error_text);
        return is_valid;
    }

    bool validateSpeed(double speed) {
        string error_text;
        bool is_valid = checkValue("speed", "скорость", speed, error_text);
        addResult("Скорость", is_valid, error_text);
        return is_valid;
    }

    bool validateAcceleration(double acceleration) {
        string error_text;
        bool is_valid = checkValue("acceleration", "ускорение", acceleration, error_text);
        addResult("Ускорение", is_valid, error_text);
        return is_valid;
    }

    double getValidationScore() {
        if (total_count == 0) {
            return 100.0;
        }
        return (static_cast<double>(valid_count) * 100.0) / total_count;
    }

    void generateValidationReport() {
        ofstream out_file("validation_report.txt");
        if (!out_file) {
            cerr << "Ошибка открытия validation_report.txt" << endl;
            return;
        }
        out_file << "Отчет валидации:\n";
        for (size_t i = 0; i < log_entries.size(); ++i) {
            out_file << log_entries[i] << "\n";
        }
        out_file << "Общий результат: " << getValidationScore() << "% данных валидны\n";
        out_file.close();
    }
};

int main() {
    DataValidator validator;
    validator.addValidationRule("x", -10000.0, 10000.0);
    validator.addValidationRule("y", -10000.0, 10000.0);
    validator.addValidationRule("z", 0.0, 5000.0);
    validator.addValidationRule("speed", 0.0, 300.0);
    validator.addValidationRule("acceleration", -20.0, 20.0);

    validator.validateCoordinates(5000.5, 3000.2, 10000.0);
    validator.validateSpeed(350.0);
    validator.validateAcceleration(25.0);
    validator.generateValidationReport();

    ifstream in_file("validation_report.txt");
    string row;
    while (getline(in_file, row)) {
        cout << row << endl;
    }
    in_file.close();
    return 0;
}
