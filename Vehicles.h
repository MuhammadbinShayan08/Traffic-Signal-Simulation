// OOP stuff used here:
// IReportable is an abstract interface,
// Car/Bus/Motorcycle/Ambulance/PlayerVehicle inherit Vehicle,
// move/getType/getSummary use polymorphism,
// there are static counters,
// operator<< is overloaded,
// and id/speed are encapsulated with getters.

#ifndef VEHICLES_H
#define VEHICLES_H

#include <iostream>
#include <string>

class Intersection;

class IReportable {
public:
    virtual std::string getSummary() const = 0;
    virtual ~IReportable() {}
};

class Vehicle : public IReportable {
protected:
    int id;
    int speed;

public:
    static int totalVehiclesProcessed;
    static int totalCars;
    static int totalBuses;
    static int totalMotorcycles;

    Vehicle(int id, int speed);
    virtual ~Vehicle();

    int getId() const;
    int getSpeed() const;

    virtual std::string getType() const = 0;
    virtual int getMaxSpeed() const { return 80; }
    virtual void move(Intersection* intersection, int signalIndex) = 0;
    virtual std::string getSummary() const override;

    friend std::ostream& operator<<(std::ostream& out, const Vehicle& vehicle);
};

class Car : public Vehicle {
public:
    Car(int id, int speed = 45);
    std::string getType() const override;
    int getMaxSpeed() const override { return 80; }
    void move(Intersection* intersection, int signalIndex) override;
    std::string getSummary() const override;
};

class Bus : public Vehicle {
public:
    Bus(int id, int speed = 35);
    std::string getType() const override;
    int getMaxSpeed() const override { return 50; }
    void move(Intersection* intersection, int signalIndex) override;
    std::string getSummary() const override;
};

class Motorcycle : public Vehicle {
public:
    Motorcycle(int id, int speed = 55);
    std::string getType() const override;
    int getMaxSpeed() const override { return 100; }
    void move(Intersection* intersection, int signalIndex) override;
    std::string getSummary() const override;
};

class Ambulance : public Vehicle {
public:
    Ambulance(int id, int speed = 75);
    std::string getType() const override;
    int getMaxSpeed() const override { return 120; }
    void move(Intersection* intersection, int signalIndex) override;
    std::string getSummary() const override;
};

class PlayerVehicle : public Vehicle {
private:
    int finesAccrued;

public:
    PlayerVehicle(int id, int speed = 40);
    std::string getType() const override;
    int getMaxSpeed() const override { return 80; }
    void move(Intersection* intersection, int signalIndex) override;
    std::string getSummary() const override;

    void addFine(int amount);
    int getFinesAccrued() const;
};

#endif