#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>

using namespace std;

struct Target {
    int id;
    string name;
    double x;
    double y;
    double z;
    double priority;
    double distance;
};

class TargetManager {
private:
    vector<Target> target_list;
    string file_path;

public:
    TargetManager(const string& filename = "targets.txt") {
        file_path = filename;
    }

    void setFilename(const string& name) {
        this->file_path = name;
    }

    void addTarget(int id, const string& name, double x, double y, double z,
                   double priority, double distance) {
        Target item;
        item.id = id;
        item.name = name;
        item.x = x;
        item.y = y;
        item.z = z;
        item.priority = priority;
        item.distance = distance;
        target_list.push_back(item);
    }

    bool removeTarget(int target_id) {
        for (size_t i = 0; i < target_list.size(); ++i) {
            if (target_list[i].id == target_id) {
                target_list.erase(target_list.begin() + i);
                return true;
            }
        }
        return false;
    }

    void saveTargetsToFile() {
        ofstream out_file(file_path);
        if (!out_file) {
            cerr << "Ошибка открытия файла " << file_path << endl;
            return;
        }
        out_file << fixed << setprecision(1);
        for (size_t i = 0; i < target_list.size(); ++i) {
            out_file << target_list[i].id << ","
                     << target_list[i].name << ","
                     << target_list[i].x << ","
                     << target_list[i].y << ","
                     << target_list[i].z << ","
                     << target_list[i].priority << ","
                     << target_list[i].distance << "\n";
        }
        out_file.close();
    }

    void loadTargetsFromFile() {
        ifstream in_file(file_path);
        if (!in_file) {
            cerr << "Ошибка открытия файла " << file_path << endl;
            return;
        }
        target_list.clear();
        string row;
        while (getline(in_file, row)) {
            if (row.empty()) {
                continue;
            }
            istringstream stream(row);
            string part;
            Target item;
            
            if (getline(stream, part, ',')) item.id = stoi(part);
            getline(stream, item.name, ',');
            if (getline(stream, part, ',')) item.x = stod(part);
            if (getline(stream, part, ',')) item.y = stod(part);
            if (getline(stream, part, ',')) item.z = stod(part);
            if (getline(stream, part, ',')) item.priority = stod(part);
            if (getline(stream, part, ',')) item.distance = stod(part);
            
            target_list.push_back(item);
        }
        in_file.close();
    }

    vector<Target> getHighPriorityTargets(double min_priority) {
        vector<Target> filtered;
        for (size_t i = 0; i < target_list.size(); ++i) {
            if (target_list[i].priority >= min_priority) {
                filtered.push_back(target_list[i]);
            }
        }
        return filtered;
    }

    void sortByDistance() {
        for (size_t i = 0; i + 1 < target_list.size(); ++i) {
            for (size_t j = 0; j + 1 < target_list.size() - i; ++j) {
                if (target_list[j].distance > target_list[j + 1].distance) {
                    Target temp = target_list[j];
                    target_list[j] = target_list[j + 1];
                    target_list[j + 1] = temp;
                }
            }
        }
    }

    static void print(const vector<Target>& list) {
        cout << fixed << setprecision(1);
        for (size_t i = 0; i < list.size(); ++i) {
            cout << "ID: " << list[i].id << ", " << list[i].name 
                 << ", Position: (" << list[i].x << ", " << list[i].y << ", " << list[i].z 
                 << "), Priority: " << list[i].priority 
                 << ", Distance: " << list[i].distance << endl;
        }
    }

    void printTargets() {
        print(target_list);
    }
};

int main() {
    TargetManager manager("targets.txt");
    manager.loadTargetsFromFile();
    manager.addTarget(4, "Name4", 200.0, 100.0, 20.0, 0.7, 1800.0);

    cout << "Цели в системе:" << endl;
    manager.printTargets();

    cout << "\nЦели с приоритетом >= 0.7:" << endl;
    TargetManager::print(manager.getHighPriorityTargets(0.7));

    manager.sortByDistance();
    cout << "\nЦели по возрастанию дальности:" << endl;
    manager.printTargets();

    manager.removeTarget(3);
    cout << "\nПосле удаления цели ID 3:" << endl;
    manager.printTargets();

    // результат сохраняем в отдельный файл, чтобы не портить входные данные
    manager.setFilename("targets_out.txt");
    manager.saveTargetsToFile();
    cout << "\nСписок целей сохранен в targets_out.txt" << endl;
    return 0;
}
