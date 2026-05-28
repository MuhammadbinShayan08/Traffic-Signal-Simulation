// OOP stuff here is pretty standard:
// classes keep data private,
// Lane owns Vehicle pointers,
// TrafficSignal overloads ++,
// and Lane copy is disabled to avoid double deletes.

#ifndef INFRASTRUCTURE_H
#define INFRASTRUCTURE_H

#include <string>
#include <vector>

#include "Vehicles.h"

enum SignalState {
    RED,
    YELLOW,
    GREEN
};

class TrafficSignal {
private:
    SignalState state;

public:
    TrafficSignal();
    TrafficSignal(SignalState initialState);

    SignalState getState() const;
    std::string getStateString() const;

    void forceGreen();
    void forceRed();

    TrafficSignal& operator++();
};

class Sensor {
private:
    int vehicleCount;
    bool emergencyDetected;
    bool operational;

public:
    Sensor();

    void update(int count, bool hasEmergency);

    int getVehicleCount() const;
    bool isEmergencyDetected() const;
    bool isOperational() const;

    void fail();
    void repair();
};

class Lane {
private:
    std::vector<Vehicle*> vehicleQueue;

public:
    Lane();
    ~Lane();

    Lane(const Lane&) = delete;
    Lane& operator=(const Lane&) = delete;

    void addVehicle(Vehicle* vehicle);
    void addVehicleFront(Vehicle* vehicle);
    Vehicle* popFrontVehicle();

    std::size_t getVehicleCount() const;
    bool hasEmergencyVehicle() const;

    const std::vector<Vehicle*>& getVehicles() const;
};

#endif