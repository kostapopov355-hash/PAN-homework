#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <limits>
#include <string>
#include <algorithm>

using namespace std;

class StandardAtmosphere {
private:
    double tempSeaLevel;
    double pressSeaLevel;
    double gravityAcc;
    double tempGradient;
    double gasConst;
    double adiabaticIndex;

public:
    StandardAtmosphere()
        : tempSeaLevel(288.15), pressSeaLevel(101325.0), gravityAcc(9.80665),
          tempGradient(0.0065), gasConst(287.05287), adiabaticIndex(1.4) {}

    double calcTemperature(double H) const {
        return tempSeaLevel - tempGradient * H;
    }

    double calcPressure(double H) const {
        double T = calcTemperature(H);
        return pressSeaLevel * pow(T / tempSeaLevel, gravityAcc / (tempGradient * gasConst));
    }

    double calcDensity(double H) const {
        return calcPressure(H) / (gasConst * calcTemperature(H));
    }

    double calcSoundSpeed(double H) const {
        return sqrt(adiabaticIndex * gasConst * calcTemperature(H));
    }
};

class AeroModelTU154 {
private:
    double wingArea;
    double liftZeroAlpha;
    double liftSlope;
    double maxLiftCoeff;
    double critAlpha;
    double zeroLiftDrag;
    double inducedFactor;

public:
    AeroModelTU154()
        : wingArea(201.0), liftZeroAlpha(-0.22), liftSlope(0.10),
          maxLiftCoeff(1.30), critAlpha(20.0), zeroLiftDrag(0.025), inducedFactor(0.043) {}

    double getRequiredCy(double weightN, double density, double velocity) const {
        return weightN / (0.5 * density * velocity * velocity * wingArea);
    }

    double getCx(double cy) const {
        return zeroLiftDrag + inducedFactor * cy * cy;
    }

    double getDragForce(double cy, double density, double velocity) const {
        return getCx(cy) * 0.5 * density * velocity * velocity * wingArea;
    }

    double getAlphaDeg(double cy) const {
        return (cy - liftZeroAlpha) / liftSlope;
    }

    bool checkStall(double cy) const {
        return (cy > maxLiftCoeff) || (getAlphaDeg(cy) > critAlpha);
    }
};

class EngineModelNK8 {
private:
    double thrustPercent;
    double gravityAcc;

public:
    EngineModelNK8(double maxThrustPercent)
        : thrustPercent(maxThrustPercent), gravityAcc(9.80665) {}

    double getThrustNewton(double H, double M) const {
        double thrustGround = 265500.0 - 156810.0 * M;
        double thrustTropo = 96600.0 - 7080.0 * M;
        double nominalThrust = thrustGround + (thrustTropo - thrustGround) * (H / 11000.0);
        return nominalThrust * (thrustPercent / 100.0);
    }

    double getSpecificFuel(double M) const {
        return 0.56 + 0.28 * M;
    }

    double getFuelFlowRate(double H, double M) const {
        double thrustKgf = getThrustNewton(H, M) / gravityAcc;
        return thrustKgf * getSpecificFuel(M) / 3600.0;
    }
};

struct ElementaryArc {
    bool isPossible = false;
    double deltaTime = 0.0;
    double deltaFuel = 0.0;
    double deltaDist = 0.0;
    double alphaDeg = 0.0;
    double thetaDeg = 0.0;
};

struct NodeState {
    double bestCost = numeric_limits<double>::infinity();
    double time = 0.0;
    double fuel = 0.0;
    double dist = 0.0;
    int prevI = -1;
    int prevJ = -1;
    int mode = -1;
    ElementaryArc arcUsed;
};

class TrajectoryOptimizer {
private:
    double initialMass;
    double g0;
    StandardAtmosphere atm;
    AeroModelTU154 aero;
    EngineModelNK8 engine;

    ElementaryArc calcElementaryArc(int mode, double V1, double H1, double V2, double H2, double currentMass) const {
        ElementaryArc arc;

        double V_mid = 0.5 * (V1 + V2);
        double H_mid = 0.5 * (H1 + H2);

        double rho = atm.calcDensity(H_mid);
        double sound = atm.calcSoundSpeed(H_mid);
        double mach = V_mid / sound;
        double thrust = engine.getThrustNewton(H_mid, mach);

        double weight = currentMass * g0;
        double cy = aero.getRequiredCy(weight, rho, V_mid);
        if (aero.checkStall(cy)) return arc;

        double drag = aero.getDragForce(cy, rho, V_mid);
        double sinTheta = 0.0;

        if (mode == 0) {
            double excessThrust = thrust - drag;
            if (excessThrust <= 0.0) return arc;
            arc.deltaTime = currentMass * (V2 - V1) / excessThrust;
            sinTheta = 0.0;
        } else if (mode == 1) {
            double excessThrust = thrust - drag;
            if (excessThrust <= 0.0) return arc;
            sinTheta = excessThrust / weight;
            if (sinTheta >= 1.0) return arc;
            arc.deltaTime = (H2 - H1) / (V_mid * sinTheta);
        } else {
            double K = (H2 - H1) / (V2 - V1);
            sinTheta = K * (thrust - drag) / (currentMass * (V_mid + K * g0));
            if (sinTheta <= 0.0 || sinTheta >= 1.0) return arc;
            double excessThrust = thrust - drag - weight * sinTheta;
            if (excessThrust <= 0.0) return arc;
            arc.deltaTime = currentMass * (V2 - V1) / excessThrust;
        }

        double cosTheta = sqrt(max(0.0, 1.0 - sinTheta * sinTheta));
        arc.deltaFuel = engine.getFuelFlowRate(H_mid, mach) * arc.deltaTime;
        arc.deltaDist = V_mid * cosTheta * arc.deltaTime;
        arc.alphaDeg = aero.getAlphaDeg(cy);
        arc.thetaDeg = asin(sinTheta) * 180.0 / 3.141592653589793;
        arc.isPossible = true;

        return arc;
    }

public:
    TrajectoryOptimizer(double massKg, double maxThrustPercent)
        : initialMass(massKg), g0(9.80665), engine(maxThrustPercent) {}

    void runOptimization(int gridN, double V0, double H0, double Vk, double Hk,
                         bool byFuel, const string& csvFilename) const {
        vector<double> V_nodes(gridN + 1), H_nodes(gridN + 1);
        for (int i = 0; i <= gridN; ++i) {
            V_nodes[i] = V0 + i * (Vk - V0) / gridN;
            H_nodes[i] = H0 + i * (Hk - H0) / gridN;
        }

        vector<vector<NodeState>> dp(gridN + 1, vector<NodeState>(gridN + 1));
        dp[0][0].bestCost = 0.0;
        dp[0][0].time = 0.0;
        dp[0][0].fuel = 0.0;
        dp[0][0].dist = 0.0;

        for (int i = 0; i <= gridN; ++i) {
            for (int j = 0; j <= gridN; ++j) {
                if (dp[i][j].bestCost == numeric_limits<double>::infinity()) continue;

                double currentMass = initialMass - dp[i][j].fuel;

                int di[3] = { 1, 0, 1 };
                int dj[3] = { 0, 1, 1 };

                for (int mode = 0; mode < 3; ++mode) {
                    int ni = i + di[mode];
                    int nj = j + dj[mode];
                    if (ni > gridN || nj > gridN) continue;

                    ElementaryArc arc = calcElementaryArc(mode, V_nodes[i], H_nodes[j], V_nodes[ni], H_nodes[nj], currentMass);
                    if (!arc.isPossible) continue;

                    double stepCost = byFuel ? arc.deltaFuel : arc.deltaTime;
                    double newCost = dp[i][j].bestCost + stepCost;

                    if (newCost < dp[ni][nj].bestCost) {
                        dp[ni][nj].bestCost = newCost;
                        dp[ni][nj].time = dp[i][j].time + arc.deltaTime;
                        dp[ni][nj].fuel = dp[i][j].fuel + arc.deltaFuel;
                        dp[ni][nj].dist = dp[i][j].dist + arc.deltaDist;
                        dp[ni][nj].prevI = i;
                        dp[ni][nj].prevJ = j;
                        dp[ni][nj].mode = mode;
                        dp[ni][nj].arcUsed = arc;
                    }
                }
            }
        }

        if (dp[gridN][gridN].bestCost == numeric_limits<double>::infinity()) {
            cout << "Траектория не найдена!\n";
            return;
        }

        vector<pair<int, int>> path;
        int ci = gridN, cj = gridN;
        while (ci != -1 && cj != -1) {
            path.push_back({ci, cj});
            int pi = dp[ci][cj].prevI;
            int pj = dp[ci][cj].prevJ;
            ci = pi;
            cj = pj;
        }
        reverse(path.begin(), path.end());

        ofstream csv(csvFilename);
        csv << "Step;Mode;V_kmh;H_m;Mass_kg;Time_s;Fuel_kg;Dist_km;Alpha_deg;Theta_deg\n";
        csv << "0;Start;" << fixed << setprecision(2) << V0 * 3.6 << ";" << H0 << ";"
            << initialMass << ";0.00;0.00;0.00;0.00;0.00\n";

        cout << "\n===============================================================================\n";
        cout << (byFuel ? "РЕЗУЛЬТАТ (ПЕРЕМЕННАЯ МАССА): МИНИМАЛЬНЫЙ РАСХОД ТОПЛИВА (lambda = 1)"
                        : "РЕЗУЛЬТАТ (ПЕРЕМЕННАЯ МАССА): МИНИМАЛЬНОЕ ВРЕМЯ ПОЛЕТА (lambda = 0)") << "\n";
        cout << "===============================================================================\n";
        cout << setw(4) << "Шаг" << setw(15) << "Манёвр" << setw(10) << "V, км/ч"
             << setw(9) << "H, м" << setw(11) << "m, кг" << setw(10) << "t, с"
             << setw(10) << "Gт, кг" << setw(10) << "L, км" << setw(9) << "alpha" << "\n";

        for (size_t k = 1; k < path.size(); ++k) {
            int i = path[k].first;
            int j = path[k].second;
            const NodeState& st = dp[i][j];

            string name = (st.mode == 0) ? "Разгон" :
                          (st.mode == 1) ? "Подъем" : "Подъем-разгон";

            double currentMass = initialMass - st.fuel;

            cout << setw(4) << k << setw(15) << name
                 << setw(10) << fixed << setprecision(1) << V_nodes[i] * 3.6
                 << setw(9) << setprecision(0) << H_nodes[j]
                 << setw(11) << setprecision(1) << currentMass
                 << setw(10) << setprecision(1) << st.time
                 << setw(10) << setprecision(1) << st.fuel
                 << setw(10) << setprecision(2) << st.dist / 1000.0
                 << setw(9) << setprecision(2) << st.arcUsed.alphaDeg << "\n";

            csv << k << ";" << name << ";"
                << fixed << setprecision(2) << V_nodes[i] * 3.6 << ";"
<< H_nodes[j] << ";" << currentMass << ";"
<< st.time << ";" << st.fuel << ";"
<< st.dist / 1000.0 << ";"
<< st.arcUsed.alphaDeg << ";" << st.arcUsed.thetaDeg << "\n";
}
const NodeState& finalState = dp[gridN][gridN];
csv.close();
cout << "-------------------------------------------------------------------------------\n";
cout << "ИТОГО: Время = " << fixed << setprecision(1) << finalState.time << " с, "
<< "Топливо = " << finalState.fuel << " кг, "
<< "Конечная масса = " << initialMass - finalState.fuel << " кг, "
<< "Дальность = " << setprecision(2) << finalState.dist / 1000.0 << " км\n";
}
};
int main() {
setlocale(LC_ALL, "Russian");
double massTU154 = 98000.0;
double maxThrustPct = 110.0;
double V0 = 330.0 / 3.6;
double H0 = 500.0;
double Vk = 900.0 / 3.6;
double Hk = 8000.0;
int N = 15;
TrajectoryOptimizer solver(massTU154, maxThrustPct);
solver.runOptimization(N, V0, H0, Vk, Hk, false, "var11_min_time.csv");
solver.runOptimization(N, V0, H0, Vk, Hk, true, "var11_min_fuel.csv");
return 0;
}
