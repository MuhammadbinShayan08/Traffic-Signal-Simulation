#include "Vehicles.h"
#include "SimulationCore.h"

using namespace std;

int Vehicle::totalVehiclesProcessed = 0;
int Vehicle::totalCars = 0;
int Vehicle::totalBuses = 0;
int Vehicle::totalMotorcycles = 0;

Vehicle::Vehicle(int id, int speed) : id(id), speed(speed) {}
Vehicle::~Vehicle() {}

int Vehicle::getId() const { return id; }
int Vehicle::getSpeed() const { return speed; }

string Vehicle::getSummary() const {
    return getType() + " #" + to_string(id) + " | Speed: " + to_string(speed) + " km/h";
}

ostream& operator<<(ostream& out, const Vehicle& vehicle) {
    out << vehicle.getType() << " #" << vehicle.getId() << " (" << vehicle.getSpeed() << " km/h)";
    return out;
}

Car::Car(int id, int speed) : Vehicle(id, speed) {}
string Car::getType() const { return "Car"; }
string Car::getSummary() const {
    return "Car #" + to_string(id) + " | Speed: " + to_string(speed) + " km/h";
}
void Car::move(Intersection* intersection, int signalIndex) {
    if (speed < getMaxSpeed()) speed += 5;
    ++totalVehiclesProcessed;
    ++totalCars;
}

Bus::Bus(int id, int speed) : Vehicle(id, speed) {}
string Bus::getType() const { return "Bus"; }
string Bus::getSummary() const {
    return "Bus #" + to_string(id) + " | Speed: " + to_string(speed) + " km/h";
}
void Bus::move(Intersection* intersection, int signalIndex) {
    if (speed < getMaxSpeed()) speed += 2;
    ++totalVehiclesProcessed;
    ++totalBuses;
}

Motorcycle::Motorcycle(int id, int speed) : Vehicle(id, speed) {}
string Motorcycle::getType() const { return "Motorcycle"; }
string Motorcycle::getSummary() const {
    return "Motorcycle #" + to_string(id) + " | Speed: " + to_string(speed) + " km/h";
}
void Motorcycle::move(Intersection* intersection, int signalIndex) {
    if (speed < getMaxSpeed()) speed += 8;
    ++totalVehiclesProcessed;
    ++totalMotorcycles;
}

Ambulance::Ambulance(int id, int speed) : Vehicle(id, speed) {}
string Ambulance::getType() const { return "Ambulance"; }
string Ambulance::getSummary() const {
    return "Ambulance #" + to_string(id) + " | Speed: " + to_string(speed) + " km/h [EMERGENCY]";
}
void Ambulance::move(Intersection* intersection, int signalIndex) {
    if (intersection != NULL)
        intersection->overrideSignalForEmergency(signalIndex);
    speed = getMaxSpeed();
    ++totalVehiclesProcessed;
}

PlayerVehicle::PlayerVehicle(int id, int speed) : Vehicle(id, speed), finesAccrued(0) {}
string PlayerVehicle::getType() const { return "PlayerCar"; }
string PlayerVehicle::getSummary() const {
    return "PlayerCar #" + to_string(id) + " | Speed: " + to_string(speed) +
           " km/h | Fines: $" + to_string(finesAccrued);
}
void PlayerVehicle::move(Intersection* intersection, int signalIndex) {
    if (speed < getMaxSpeed()) speed += 5;
    ++totalVehiclesProcessed;
}
void PlayerVehicle::addFine(int amount) { finesAccrued += amount; }
int PlayerVehicle::getFinesAccrued() const { return finesAccrued; }