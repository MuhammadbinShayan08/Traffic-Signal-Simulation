// OOP used in this file:
// SimulationEngine keeps most state private,
// it composes Intersection + PlayerVehicle,
// custom exceptions inherit runtime_error,
// ReportGenerator uses a template helper,
// and friend is used so reports can read Intersection internals.

#ifndef SIMULATIONCORE_H
#define SIMULATIONCORE_H

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <stdexcept>

#include "Infrastructure.h"

namespace sf {
class RenderWindow;
class Font;
}

class GridlockException : public std::runtime_error {
public:
    GridlockException(const std::string& message) : std::runtime_error(message) {}
};

class SensorFailureException : public std::runtime_error {
public:
    SensorFailureException(const std::string& message) : std::runtime_error(message) {}
};

class TrafficViolationException : public std::runtime_error {
public:
    TrafficViolationException(const std::string& message) : std::runtime_error(message) {}
};

class ReportGenerator;

class Intersection {
    friend class ReportGenerator;

private:
    Lane lanes[4];
    TrafficSignal signals[4];
    Sensor sensors[4];
    int intersectionId;
    int tickCounter;
    int activeLane;
    bool activeLaneIsYellow;
    int greenTicksRemaining = 0;

    void refreshSensors();

public:
    Intersection(int id = 0);

    void setId(int id);
    int getId() const;

    void spawnRandomTraffic(std::vector<std::string>& events);
    void spawnAmbulance(int laneIndex, std::vector<std::string>& events);
    void advance(std::vector<std::string>& events);
    void forceGridlock(std::vector<std::string>& events);

    void overrideSignalForEmergency(int laneIndex);

    std::string getSignalState(int laneIndex) const;
    int getLaneVehicleCount(int laneIndex) const;
    const Lane& getLane(int laneIndex) const;
    Vehicle* popFrontVehicleForLane(int laneIndex);

    void validateSensors() const;
};

class ReportGenerator {
public:
    template <typename T>
    static T calculateAverage(T totalSum, int totalCount) {
        if (totalCount <= 0) return (T)0;
        return totalSum / (T)totalCount;
    }

    static void writeReport(const Intersection& intersection,
                            const PlayerVehicle& playerVehicle,
                            int simulationTicks);
};

enum class SimMode { MANUAL, AUTO };

class SimulationEngine {
private:
    struct AnimatedVehicleState {
        Vehicle* vehicle;
        std::string type;
        int lane;
        float elapsedSeconds;
        float durationSeconds;
        bool isEmergency;
        bool isPlayerCar;
    };

    Intersection intersection;
    PlayerVehicle* playerVehicle;
    std::vector<std::string> eventLog;
    std::vector<AnimatedVehicleState> animatedVehicles;
    int simulationTicks;
    bool running;
    SimMode simMode = SimMode::MANUAL;
    float autoTickTimer = 0.f;
    float autoTickInterval = 3.0f;
    int selectedLane;
    bool playerModeAccelerate;
    float animationProgress;
    float spawnTimer;
    float signalCycleTimer;
    float greenFlowTimer;
    float glowTime;

    // Night/Day mode
    bool isDayMode = true;

    // Pedestrian system
    float pedestrianTimer = 0.f;
    bool pedestriansActive[4] = {false, false, false, false};

    void addEvent(const std::string& message);
    void draw(sf::RenderWindow& window, const sf::Font& font, bool hasFont) const;
    void updateAnimations(float deltaSeconds);
    void processGreenLaneFlow(float deltaSeconds);
    void pushAnimatedVehicle(Vehicle* vehicle,
                             const std::string& type,
                             int lane,
                             float durationSeconds,
                             bool isEmergency,
                             bool isPlayerCar);

    void advanceSimulation();
    void spawnAmbulance();
    void drivePlayerCar();
    void forceGridlock();
    void endSimulation();
    void generateReport();

public:
    SimulationEngine();
    ~SimulationEngine();

    void run();
};

#endif