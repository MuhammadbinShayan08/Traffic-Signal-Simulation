#include "SimulationCore.h"

using namespace std;

int main() {
    try {
        SimulationEngine engine;
        engine.run();
    } catch (const exception& ex) {
        cout << "Fatal error: " << ex.what() << "\n";
    }
    return 0;
}