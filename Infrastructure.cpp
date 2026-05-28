#include "Infrastructure.h"

using namespace std;

TrafficSignal::TrafficSignal() : state(RED) {}
TrafficSignal::TrafficSignal(SignalState initialState) : state(initialState) {}

SignalState TrafficSignal::getState() const { return state; }

string TrafficSignal::getStateString() const {
    if (state == RED) return "Red";
    if (state == YELLOW) return "Yellow";
    return "Green";
}

void TrafficSignal::forceGreen() { state = GREEN; }
void TrafficSignal::forceRed() { state = RED; }

TrafficSignal& TrafficSignal::operator++() {
    if (state == RED) state = GREEN;
    else if (state == GREEN) state = YELLOW;
    else state = RED;
    return *this;
}

Sensor::Sensor() : vehicleCount(0), emergencyDetected(false), operational(true) {}

void Sensor::update(int count, bool hasEmergency) {
    vehicleCount = count;
    emergencyDetected = hasEmergency;
}

int Sensor::getVehicleCount() const { return vehicleCount; }
bool Sensor::isEmergencyDetected() const { return emergencyDetected; }
bool Sensor::isOperational() const { return operational; }
void Sensor::fail() { operational = false; }
void Sensor::repair() { operational = true; }

Lane::Lane() {}

Lane::~Lane() {
    for (size_t i = 0; i < vehicleQueue.size(); ++i)
        delete vehicleQueue[i];
    vehicleQueue.clear();
}

void Lane::addVehicle(Vehicle* vehicle) {
    if (vehicle != NULL)
        vehicleQueue.push_back(vehicle);
}

void Lane::addVehicleFront(Vehicle* vehicle) {
    if (vehicle != NULL)
        vehicleQueue.insert(vehicleQueue.begin(), vehicle);
}

Vehicle* Lane::popFrontVehicle() {
    if (vehicleQueue.empty()) return NULL;
    Vehicle* front = vehicleQueue.front();
    vehicleQueue.erase(vehicleQueue.begin());
    return front;
}

size_t Lane::getVehicleCount() const { return vehicleQueue.size(); }

bool Lane::hasEmergencyVehicle() const {
    for (size_t i = 0; i < vehicleQueue.size(); ++i) {
        if (dynamic_cast<Ambulance*>(vehicleQueue[i]) != NULL)
            return true;
    }
    return false;
}

const vector<Vehicle*>& Lane::getVehicles() const { return vehicleQueue; }