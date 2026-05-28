#include "SimulationCore.h"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <optional>
#include <sstream>

using namespace std;

namespace {
int gNextVehicleId = 1;
int getNextVehicleId() { return gNextVehicleId++; }

sf::Color signalToColor(const string& signal) {
    if (signal == "Green") return sf::Color(46, 204, 113);
    if (signal == "Yellow") return sf::Color(241, 196, 15);
    return sf::Color(231, 76, 60);
}

sf::Color vehicleTypeToColor(const string& vehicleType) {
    if (vehicleType == "Car") return sf::Color(52, 152, 219);
    if (vehicleType == "Bus") return sf::Color(243, 156, 18);
    if (vehicleType == "Motorcycle") return sf::Color(155, 89, 182);
    if (vehicleType == "Ambulance") return sf::Color(236, 240, 241);
    return sf::Color(189, 195, 199);
}

string laneName(int laneIndex) {
    switch (laneIndex) {
        case 0: return "North";
        case 1: return "East";
        case 2: return "South";
        default: return "West";
    }
}

sf::Vector2f vehicleSizeFromType(const string& type, bool horizontal) {
    if (type == "Bus")
        return horizontal ? sf::Vector2f(58.f, 26.f) : sf::Vector2f(26.f, 58.f);
    if (type == "Motorcycle")
        return horizontal ? sf::Vector2f(28.f, 14.f) : sf::Vector2f(14.f, 28.f);
    if (type == "Ambulance")
        return horizontal ? sf::Vector2f(50.f, 26.f) : sf::Vector2f(26.f, 50.f);
    if (type == "PlayerCar")
        return horizontal ? sf::Vector2f(46.f, 24.f) : sf::Vector2f(24.f, 46.f);
    return horizontal ? sf::Vector2f(42.f, 24.f) : sf::Vector2f(24.f, 42.f);
}

sf::Vector2f laneQueuePosition(const sf::Vector2f& center, int lane, size_t queueIndex, const sf::Vector2f& size) {
    sf::Vector2f pos;
    if (lane == 0)
        pos = {center.x - 34.f, center.y - 230.f - (float)queueIndex * (size.y + 10.f)};
    else if (lane == 1)
        pos = {center.x + 170.f + (float)queueIndex * (size.x + 10.f), center.y - 34.f};
    else if (lane == 2)
        pos = {center.x + 10.f, center.y + 170.f + (float)queueIndex * (size.y + 10.f)};
    else
        pos = {center.x - 230.f - (float)queueIndex * (size.x + 10.f), center.y + 10.f};

    pos.x = std::clamp(pos.x, 10.f, 880.f);
    return pos;
}

sf::Vector2f laneStopLinePosition(const sf::Vector2f& center, int lane, const sf::Vector2f& size, bool isPlayerCar) {
    const float playerOffset = isPlayerCar ? 0.f : 20.f;
    if (lane == 0) return {center.x - 34.f, center.y - 145.f + playerOffset};
    if (lane == 1) return {center.x + 115.f - playerOffset, center.y - 34.f};
    if (lane == 2) return {center.x + 10.f, center.y + 115.f - playerOffset};
    return {center.x - 145.f + playerOffset, center.y + 10.f};
}

sf::Vector2f laneExitPosition(const sf::Vector2f& center, int lane, const sf::Vector2f& size, float mapWidth, float mapHeight) {
    if (lane == 0) return {center.x - 34.f, mapHeight + size.y + 20.f};
    if (lane == 1) return {-size.x - 20.f, center.y - 34.f};
    if (lane == 2) return {center.x + 10.f, -size.y - 20.f};
    return {mapWidth + size.x + 20.f, center.y + 10.f};
}

sf::Vector2f lerpVector(const sf::Vector2f& start, const sf::Vector2f& end, float t) {
    return {start.x + (end.x - start.x) * t, start.y + (end.y - start.y) * t};
}

void drawVehicleHeadlights(sf::RenderWindow& window, const sf::Vector2f& position,
                           const sf::Vector2f& size, int lane, bool nightMode) {
    const float radius = 2.6f;
    sf::Color lightColor = nightMode ? sf::Color(255, 255, 180) : sf::Color::White;

    if (nightMode) {
        // soft glow behind headlights in night mode
        sf::CircleShape glow(8.f);
        glow.setFillColor(sf::Color(255, 255, 180, 60));
        if (lane == 0) glow.setPosition({position.x + 2.f, position.y + size.y - 12.f});
        else if (lane == 1) glow.setPosition({position.x - 4.f, position.y + size.y * 0.5f - 8.f});
        else if (lane == 2) glow.setPosition({position.x + 2.f, position.y - 4.f});
        else glow.setPosition({position.x + size.x - 12.f, position.y + size.y * 0.5f - 8.f});
        window.draw(glow);
    }

    sf::CircleShape lightA(radius), lightB(radius);
    lightA.setFillColor(lightColor);
    lightB.setFillColor(lightColor);

    if (lane == 0) {
        lightA.setPosition({position.x + 4.f, position.y + size.y - 6.f});
        lightB.setPosition({position.x + size.x - 8.f, position.y + size.y - 6.f});
    } else if (lane == 1) {
        lightA.setPosition({position.x + 2.f, position.y + 4.f});
        lightB.setPosition({position.x + 2.f, position.y + size.y - 8.f});
    } else if (lane == 2) {
        lightA.setPosition({position.x + 4.f, position.y + 2.f});
        lightB.setPosition({position.x + size.x - 8.f, position.y + 2.f});
    } else {
        lightA.setPosition({position.x + size.x - 6.f, position.y + 4.f});
        lightB.setPosition({position.x + size.x - 6.f, position.y + size.y - 8.f});
    }

    window.draw(lightA);
    window.draw(lightB);
}

void drawVehicleSprite(sf::RenderWindow& window, const string& type, int lane,
                       const sf::Vector2f& position, const sf::Vector2f& size,
                       bool emergencyBlink, bool nightMode,
                       const sf::Font& font, bool hasFont) {
    const bool horizontal = lane == 1 || lane == 3;

    // Motorcycle: distinct narrow sprite with wheels
    if (type == "Motorcycle") {
        sf::RectangleShape frame(size);
        frame.setPosition(position);
        frame.setFillColor(sf::Color(155, 89, 182));
        frame.setOutlineColor(sf::Color::Black);
        frame.setOutlineThickness(1.f);
        window.draw(frame);

        sf::CircleShape wheel(4.f);
        wheel.setFillColor(sf::Color(25, 25, 25));
        if (horizontal) {
            wheel.setPosition({position.x + 2.f, position.y + size.y - 5.f});
            window.draw(wheel);
            wheel.setPosition({position.x + size.x - 10.f, position.y + size.y - 5.f});
            window.draw(wheel);
        } else {
            wheel.setPosition({position.x + size.x * 0.5f - 4.f, position.y + 1.f});
            window.draw(wheel);
            wheel.setPosition({position.x + size.x * 0.5f - 4.f, position.y + size.y - 9.f});
            window.draw(wheel);
        }
        drawVehicleHeadlights(window, position, size, lane, nightMode);
        return;
    }

    //  Colors 
    sf::Color bodyColor = vehicleTypeToColor(type);
    if (type == "PlayerCar") bodyColor = sf::Color(244, 196, 48);
    if (type == "Ambulance") bodyColor = emergencyBlink ? sf::Color(250, 250, 250) : sf::Color(220, 35, 35);

    sf::RectangleShape body(size);
    body.setPosition(position);
    body.setFillColor(bodyColor);
    body.setOutlineColor(sf::Color::Black);
    body.setOutlineThickness((type == "PlayerCar" || type == "Ambulance") ? 2.5f : 1.f);
    window.draw(body);

    // --- Bus windows ---
    if (type == "Bus") {
        const int windowCount = horizontal ? 4 : 3;
        for (int i = 0; i < windowCount; ++i) {
            sf::RectangleShape pane(horizontal ? sf::Vector2f(8.f, 6.f) : sf::Vector2f(6.f, 8.f));
            pane.setFillColor(sf::Color(210, 235, 255));
            if (horizontal)
                pane.setPosition({position.x + 8.f + (float)i * 11.f, position.y + 4.f});
            else
                pane.setPosition({position.x + 4.f, position.y + 8.f + (float)i * 13.f});
            window.draw(pane);
        }
    } else if (type != "Ambulance" && type != "PlayerCar") {
        // Car windshield
        sf::RectangleShape windshield(horizontal ? sf::Vector2f(size.x * 0.42f, 7.f)
                                                 : sf::Vector2f(7.f, size.y * 0.42f));
        windshield.setFillColor(sf::Color(200, 235, 255, 220));
        if (horizontal)
            windshield.setPosition({position.x + size.x * 0.28f, position.y + 3.f});
        else
            windshield.setPosition({position.x + 3.f, position.y + size.y * 0.28f});
        window.draw(windshield);
    }

    // --- Ambulance cross ---
    if (type == "Ambulance") {
        sf::RectangleShape crossA(horizontal ? sf::Vector2f(14.f, 4.f) : sf::Vector2f(4.f, 14.f));
        sf::RectangleShape crossB(horizontal ? sf::Vector2f(4.f, 14.f) : sf::Vector2f(14.f, 4.f));
        crossA.setFillColor(sf::Color::White);
        crossB.setFillColor(sf::Color::White);
        crossA.setPosition({position.x + size.x * 0.5f - crossA.getSize().x * 0.5f,
                            position.y + size.y * 0.5f - crossA.getSize().y * 0.5f});
        crossB.setPosition({position.x + size.x * 0.5f - crossB.getSize().x * 0.5f,
                            position.y + size.y * 0.5f - crossB.getSize().y * 0.5f});
        window.draw(crossA);
        window.draw(crossB);
    }

    // --- PlayerCar: stripe + "P" label ---
    if (type == "PlayerCar") {
        sf::RectangleShape stripe(horizontal ? sf::Vector2f(size.x - 8.f, 3.f)
                                             : sf::Vector2f(3.f, size.y - 8.f));
        stripe.setFillColor(sf::Color(120, 90, 10));
        if (horizontal)
            stripe.setPosition({position.x + 4.f, position.y + size.y * 0.5f - 1.5f});
        else
            stripe.setPosition({position.x + size.x * 0.5f - 1.5f, position.y + 4.f});
        window.draw(stripe);

        if (hasFont) {
            sf::Text label(font, "P", 11);
            label.setFillColor(sf::Color::Black);
            label.setStyle(sf::Text::Bold);
            sf::FloatRect bounds = label.getLocalBounds();
            label.setPosition({position.x + size.x * 0.5f - bounds.size.x * 0.5f,
                               position.y + size.y * 0.5f - bounds.size.y * 0.5f - 2.f});
            window.draw(label);
        }
    }

    drawVehicleHeadlights(window, position, size, lane, nightMode);
}

}

// --- Intersection ---

Intersection::Intersection(int id)
    : intersectionId(id), tickCounter(0), activeLane(0), activeLaneIsYellow(false) {
    for (int lane = 0; lane < 4; ++lane) signals[lane].forceRed();
    signals[0].forceGreen();
    refreshSensors();
}

void Intersection::setId(int id) { intersectionId = id; }
int Intersection::getId() const { return intersectionId; }

void Intersection::refreshSensors() {
    for (int lane = 0; lane < 4; ++lane)
        sensors[lane].update((int)lanes[lane].getVehicleCount(),
                             lanes[lane].hasEmergencyVehicle());
}

void Intersection::validateSensors() const {
    for (int lane = 0; lane < 4; ++lane) {
        if (!sensors[lane].isOperational())
            throw SensorFailureException("Sensor failure at Intersection " + to_string(intersectionId) +
                                         ", Lane " + to_string(lane + 1));
    }
}

void Intersection::spawnRandomTraffic(vector<string>& events) {
    try {
        for (int lane = 0; lane < 4; ++lane) {
            int spawnCount = rand() % 3;
            for (int i = 0; i < spawnCount; ++i) {
                int typeRoll = rand() % 3;
                Vehicle* v = NULL;
                if (typeRoll == 0) v = new Car(getNextVehicleId());
                else if (typeRoll == 1) v = new Bus(getNextVehicleId());
                else v = new Motorcycle(getNextVehicleId());
                lanes[lane].addVehicle(v);
            }
        }
        if ((rand() % 35) == 0) sensors[rand() % 4].fail();
        refreshSensors();
    } catch (const exception& ex) {
        events.push_back("Intersection " + to_string(intersectionId) + ": " + ex.what());
    }
}

void Intersection::spawnAmbulance(int laneIndex, vector<string>& events) {
    try {
        if (laneIndex < 0 || laneIndex >= 4)
            throw out_of_range("Invalid lane for ambulance dispatch.");
        lanes[laneIndex].addVehicleFront(new Ambulance(getNextVehicleId()));
        overrideSignalForEmergency(laneIndex);
        events.push_back("Intersection " + to_string(intersectionId) +
                         ": Ambulance dispatched on Lane " + to_string(laneIndex + 1));
        refreshSensors();
    } catch (const exception& ex) {
        events.push_back("Intersection " + to_string(intersectionId) + ": " + ex.what());
    }
}

void Intersection::advance(vector<string>& events) {
    try {
        ++tickCounter;

        if (!activeLaneIsYellow) {
            if (greenTicksRemaining > 0) --greenTicksRemaining;
            if (greenTicksRemaining == 0) {
                ++signals[activeLane];
                activeLaneIsYellow = true;
            }
        } else {
            ++signals[activeLane];

            // CLOCKWISE rotation: 0(North)->1(East)->2(South)->3(West)->0
            activeLane = (activeLane + 1) % 4;

            for (int lane = 0; lane < 4; ++lane) signals[lane].forceRed();
            signals[activeLane].forceGreen();
            activeLaneIsYellow = false;

            const int carCount = (int)lanes[activeLane].getVehicleCount();
            const float scaled = ((float)carCount / 10.0f) * (6.0f - 1.0f) + 1.0f;
            greenTicksRemaining = std::clamp((int)scaled, 1, 6);
        }

        refreshSensors();
        validateSensors();

        for (int lane = 0; lane < 4; ++lane) {
            if (lanes[lane].getVehicleCount() > 10)
                throw GridlockException("Gridlock detected at Intersection " + to_string(intersectionId) +
                                        ", Lane " + to_string(lane + 1));
        }

        refreshSensors();
        events.push_back("Intersection " + to_string(intersectionId) + " ticked to " + to_string(tickCounter));
    } catch (const SensorFailureException& ex) {
        events.push_back(ex.what());
        for (int lane = 0; lane < 4; ++lane) sensors[lane].repair();
        events.push_back("Intersection " + to_string(intersectionId) + ": sensors auto-recovered.");
    } catch (const GridlockException& ex) {
        events.push_back(ex.what());
    } catch (const exception& ex) {
        events.push_back("Intersection " + to_string(intersectionId) + ": " + ex.what());
    }
}

void Intersection::forceGridlock(vector<string>& events) {
    try {
        for (int lane = 0; lane < 4; ++lane)
            for (int i = 0; i < 12; ++i)
                lanes[lane].addVehicle(new Car(getNextVehicleId()));
        refreshSensors();
        throw GridlockException("Forced gridlock at Intersection " + to_string(intersectionId));
    } catch (const GridlockException& ex) {
        events.push_back(ex.what());
    }
}

void Intersection::overrideSignalForEmergency(int laneIndex) {
    if (laneIndex < 0 || laneIndex >= 4) return;
    for (int lane = 0; lane < 4; ++lane) signals[lane].forceRed();
    signals[laneIndex].forceGreen();
    activeLane = laneIndex;
    activeLaneIsYellow = false;
}

string Intersection::getSignalState(int laneIndex) const {
    if (laneIndex < 0 || laneIndex >= 4) return "N/A";
    return signals[laneIndex].getStateString();
}

int Intersection::getLaneVehicleCount(int laneIndex) const {
    if (laneIndex < 0 || laneIndex >= 4) return 0;
    return (int)lanes[laneIndex].getVehicleCount();
}

const Lane& Intersection::getLane(int laneIndex) const {
    if (laneIndex < 0 || laneIndex >= 4) throw out_of_range("Lane index out of range.");
    return lanes[laneIndex];
}

Vehicle* Intersection::popFrontVehicleForLane(int laneIndex) {
    if (laneIndex < 0 || laneIndex >= 4) return NULL;
    Vehicle* v = lanes[laneIndex].popFrontVehicle();
    refreshSensors();
    return v;
}

// --- ReportGenerator ---

void ReportGenerator::writeReport(const Intersection& intersection,
                                  const PlayerVehicle& playerVehicle,
                                  int simulationTicks) {
    ofstream f("traffic_report.txt");
    if (!f.is_open()) return;

    int total = 0, count = 0, peakIdx = 0, peakCount = -1;

    f << "Smart Traffic Simulation Report\n";
    f << "================================\n\n";
    f << "Intersection " << intersection.intersectionId << "\n";

    for (int lane = 0; lane < 4; ++lane) {
        f << "  Lane " << (lane + 1)
          << " | Signal: " << intersection.signals[lane].getStateString()
          << " | Vehicles: " << intersection.sensors[lane].getVehicleCount()
          << " | Emergency: " << (intersection.sensors[lane].isEmergencyDetected() ? "Yes" : "No")
          << "\n";

        // Print vehicle summaries using IReportable::getSummary()
        const vector<Vehicle*>& vehicles = intersection.lanes[lane].getVehicles();
        for (size_t i = 0; i < vehicles.size(); ++i)
            f << "    -> " << vehicles[i]->getSummary() << "\n";

        total += intersection.sensors[lane].getVehicleCount();
        ++count;
        if (intersection.sensors[lane].getVehicleCount() > peakCount) {
            peakCount = intersection.sensors[lane].getVehicleCount();
            peakIdx = lane;
        }
    }

    f << "Peak lane: Lane " << (peakIdx + 1) << " with " << peakCount << " vehicles\n\n";

    double avg = calculateAverage((double)total, count);

    f << "Global Statistics\n";
    f << "-----------------\n";
    f << "Simulation ticks: " << simulationTicks << "\n";
    f << "Vehicles processed: " << Vehicle::totalVehiclesProcessed << "\n";
    f << "Cars: " << Vehicle::totalCars << "\n";
    f << "Buses: " << Vehicle::totalBuses << "\n";
    f << "Motorcycles: " << Vehicle::totalMotorcycles << "\n";
    f << "Average vehicles per sensor: " << avg << "\n";
    f << "Player fines accrued: $" << playerVehicle.getFinesAccrued() << "\n";
    f << "\nPlayer Summary: " << playerVehicle.getSummary() << "\n";

    f.close();
}

// --- SimulationEngine ---

SimulationEngine::SimulationEngine()
    : intersection(1),
      playerVehicle(new PlayerVehicle(9000)),
      simulationTicks(0),
      running(true),
      selectedLane(0),
      playerModeAccelerate(false),
      animationProgress(0.f),
      spawnTimer(0.f),
      signalCycleTimer(0.f),
      greenFlowTimer(0.f),
            glowTime(0.f) {
        srand((unsigned int)time(NULL));
    eventLog.push_back("Traffic control center online.");
    eventLog.push_back("Controls: 1=Signal 2=Ambulance 3=Drive 4=Gridlock 5=End 6=Report N=Night M=Auto");

    vector<string> startupEvents;
    intersection.spawnRandomTraffic(startupEvents);
    for (size_t i = 0; i < startupEvents.size(); ++i)
        addEvent(startupEvents[i]);
}

SimulationEngine::~SimulationEngine() {
    for (size_t i = 0; i < animatedVehicles.size(); ++i) {
        delete animatedVehicles[i].vehicle;
        animatedVehicles[i].vehicle = NULL;
    }
    animatedVehicles.clear();
    delete playerVehicle;
    playerVehicle = NULL;
}

void SimulationEngine::addEvent(const string& message) {
    eventLog.push_back(message);
    if (eventLog.size() > 16) eventLog.erase(eventLog.begin());
}

void SimulationEngine::pushAnimatedVehicle(Vehicle* vehicle, const string& type, int lane,
                                           float durationSeconds, bool isEmergency, bool isPlayerCar) {
    AnimatedVehicleState state;
    state.vehicle = vehicle;
    state.type = type;
    state.lane = lane;
    state.elapsedSeconds = 0.f;
    state.durationSeconds = durationSeconds;
    state.isEmergency = isEmergency;
    state.isPlayerCar = isPlayerCar;
    animatedVehicles.push_back(state);
}

void SimulationEngine::updateAnimations(float deltaSeconds) {
    glowTime += deltaSeconds;

    float maxProgress = 0.f;
    for (size_t i = 0; i < animatedVehicles.size(); ++i) {
        animatedVehicles[i].elapsedSeconds += deltaSeconds;
        float p = animatedVehicles[i].elapsedSeconds / animatedVehicles[i].durationSeconds;
        p = std::clamp(p, 0.f, 1.f);
        if (p > maxProgress) maxProgress = p;
    }
    animationProgress = maxProgress;

    animatedVehicles.erase(
        remove_if(animatedVehicles.begin(), animatedVehicles.end(), [&](AnimatedVehicleState& s) {
            if (s.elapsedSeconds < s.durationSeconds) return false;
            if (s.vehicle != NULL) {
                s.vehicle->move(&intersection, s.lane);
                delete s.vehicle;
                s.vehicle = NULL;
            }
            if (s.isEmergency) addEvent("Emergency vehicle cleared " + laneName(s.lane) + " lane.");
            return true;
        }),
        animatedVehicles.end());
}

void SimulationEngine::processGreenLaneFlow(float deltaSeconds) {
    if (!running) return;
    greenFlowTimer += deltaSeconds;
    while (greenFlowTimer >= 0.55f) {
        greenFlowTimer -= 0.55f;
        for (int lane = 0; lane < 4; ++lane) {
            if (intersection.getSignalState(lane) != "Green") continue;
            bool alreadyAnimating = false;
            for (size_t i = 0; i < animatedVehicles.size(); ++i) {
                if (animatedVehicles[i].lane == lane && !animatedVehicles[i].isPlayerCar) {
                    alreadyAnimating = true;
                    break;
                }
            }
            if (alreadyAnimating) continue;
            Vehicle* v = intersection.popFrontVehicleForLane(lane);
            if (v != NULL) {
                float dur = v->getType() == "Motorcycle" ? 0.75f : 1.0f;
                pushAnimatedVehicle(v, v->getType(), lane, dur, false, false);
                addEvent(v->getType() + " passed on " + laneName(lane) + " lane.");
            }
        }
    }
}

void SimulationEngine::draw(sf::RenderWindow& window, const sf::Font& font, bool hasFont) const {
    const float mapWidth = 920.f;
    const float mapHeight = 860.f;
    const sf::Vector2f center(mapWidth * 0.5f, 430.f);

    // Theme colors based on day/night
    sf::Color colMapBg    = isDayMode ? sf::Color(28, 35, 42)    : sf::Color(8, 10, 15);
    sf::Color colRoad     = isDayMode ? sf::Color(72, 72, 72)    : sf::Color(30, 30, 40);
    sf::Color colPanel    = isDayMode ? sf::Color(17, 22, 28)    : sf::Color(5, 7, 12);
    sf::Color colText     = isDayMode ? sf::Color(230, 230, 230) : sf::Color(180, 200, 255);

    // Map background
    sf::RectangleShape mapPanel({mapWidth, 860.f});
    mapPanel.setFillColor(colMapBg);
    window.draw(mapPanel);

    // Right panel
    sf::RectangleShape sidePanel({480.f, 860.f});
    sidePanel.setPosition({mapWidth, 0.f});
    sidePanel.setFillColor(colPanel);
    window.draw(sidePanel);

    // Roads
    sf::RectangleShape horizontalRoad({760.f, 170.f});
    horizontalRoad.setPosition({center.x - 380.f, center.y - 85.f});
    horizontalRoad.setFillColor(colRoad);
    window.draw(horizontalRoad);

    sf::RectangleShape verticalRoad({170.f, 760.f});
    verticalRoad.setPosition({center.x - 85.f, center.y - 380.f});
    verticalRoad.setFillColor(colRoad);
    window.draw(verticalRoad);

    // Center dividers
    sf::RectangleShape hDiv({760.f, 4.f});
    hDiv.setPosition({center.x - 380.f, center.y - 2.f});
    hDiv.setFillColor(sf::Color(241, 196, 15));
    window.draw(hDiv);

    sf::RectangleShape vDiv({4.f, 760.f});
    vDiv.setPosition({center.x - 2.f, center.y - 380.f});
    vDiv.setFillColor(sf::Color(241, 196, 15));
    window.draw(vDiv);

    // crosswalk stripes
    const float boxHalf = 85.f;
    struct CrosswalkDef { float x, y; bool horizontal; };
    CrosswalkDef crosswalks[4] = {
        {center.x - 15.f, center.y - boxHalf - 6.f, true},  // top
        {center.x - 15.f, center.y + boxHalf - 2.f, true},  // bottom
        {center.x - boxHalf - 6.f, center.y - 15.f, false}, // left
        {center.x + boxHalf - 2.f, center.y - 15.f, false}  // right
    };

    for (int c = 0; c < 4; ++c) {
        for (int s = 0; s < 4; ++s) {
            sf::RectangleShape stripe(crosswalks[c].horizontal
                ? sf::Vector2f(20.f, 3.f) : sf::Vector2f(3.f, 20.f));
            stripe.setFillColor(sf::Color(255, 255, 255, 180));
            if (crosswalks[c].horizontal)
                stripe.setPosition({crosswalks[c].x + (float)s * 8.f, crosswalks[c].y});
            else
                stripe.setPosition({crosswalks[c].x, crosswalks[c].y + (float)s * 8.f});
            window.draw(stripe);
        }
    }

    // pedestrians + WALK/WAIT labels
    struct PedCrosswalk {
        float px1, py1;
        float px2, py2;
        float lx, ly;
    };

    // boxHalf = 85.f, push pedestrians 40px further out from that
    PedCrosswalk pedData[4] = {
        // North crosswalk - top of intersection, pedestrians above it
        {center.x - 22.f, center.y - boxHalf - 45.f,
         center.x - 8.f,  center.y - boxHalf - 45.f,
            center.x - 14.f, center.y - 92.f},
        // East crosswalk - right side
        {center.x + boxHalf + 30.f, center.y - 22.f,
         center.x + boxHalf + 30.f, center.y - 8.f,
            center.x + 112.f, center.y + 24.f},
        // South crosswalk - bottom
        {center.x - 22.f, center.y + boxHalf + 30.f,
         center.x - 8.f,  center.y + boxHalf + 30.f,
            center.x - 14.f, center.y + 146.f},
        // West crosswalk - left side
        {center.x - boxHalf - 45.f, center.y - 22.f,
         center.x - boxHalf - 45.f, center.y - 8.f,
            center.x - 136.f, center.y + 24.f}
    };

    for (int c = 0; c < 4; ++c) {
        // Draw pedestrian figures only when WALK (signal is Red)
        if (pedestriansActive[c]) {
            // pedestrian 1
            sf::CircleShape head1(5.f);
            head1.setFillColor(sf::Color(255, 200, 150));
            head1.setPosition({pedData[c].px1, pedData[c].py1});
            window.draw(head1);
            sf::RectangleShape body1({4.f, 8.f});
            body1.setFillColor(sf::Color(60, 120, 200));
            body1.setPosition({pedData[c].px1 + 1.f, pedData[c].py1 + 10.f});
            window.draw(body1);

            // pedestrian 2
            sf::CircleShape head2(5.f);
            head2.setFillColor(sf::Color(255, 200, 150));
            head2.setPosition({pedData[c].px2, pedData[c].py2});
            window.draw(head2);
            sf::RectangleShape body2({4.f, 8.f});
            body2.setFillColor(sf::Color(60, 120, 200));
            body2.setPosition({pedData[c].px2 + 1.f, pedData[c].py2 + 10.f});
            window.draw(body2);
        }

        // Always show WALK or WAIT label
        if (hasFont) {
            sf::Text wLabel(font, pedestriansActive[c] ? "WALK" : "WAIT", 12);
            wLabel.setFillColor(pedestriansActive[c] ? sf::Color(46, 204, 113) : sf::Color(231, 76, 60));
            wLabel.setPosition({pedData[c].lx, pedData[c].ly});
            window.draw(wLabel);
        }
    }

    // traffic lights
    const float glowRadius = isDayMode ? 28.f : 42.f;
    const std::array<sf::Vector2f, 4> lightCenters = {
        sf::Vector2f(center.x + 2.f,   center.y - 124.f),
        sf::Vector2f(center.x + 126.f, center.y + 2.f),
        sf::Vector2f(center.x + 2.f,   center.y + 124.f),
        sf::Vector2f(center.x - 122.f, center.y + 2.f)
    };

    for (int lane = 0; lane < 4; ++lane) {
        const int pulse = 64 + (int)(40.f * (0.5f + 0.5f * sin(glowTime * 4.f + (float)lane)));
        sf::CircleShape glow(glowRadius);
        sf::Color glowColor = signalToColor(intersection.getSignalState(lane));
        glowColor.a = (unsigned char)pulse;
        glow.setPosition({lightCenters[lane].x - glowRadius, lightCenters[lane].y - glowRadius});
        glow.setFillColor(glowColor);
        window.draw(glow);

        sf::CircleShape light(14.f);
        light.setPosition({lightCenters[lane].x - 14.f, lightCenters[lane].y - 14.f});
        light.setFillColor(signalToColor(intersection.getSignalState(lane)));
        light.setOutlineColor(sf::Color::Black);
        light.setOutlineThickness(2.f);
        window.draw(light);

        if (lane == selectedLane) {
            sf::CircleShape marker(20.f);
            marker.setPosition({lightCenters[lane].x - 20.f, lightCenters[lane].y - 20.f});
            marker.setFillColor(sf::Color::Transparent);
            marker.setOutlineColor(sf::Color(52, 152, 219));
            marker.setOutlineThickness(3.f);
            window.draw(marker);
        }
    }

    // vehicle queues (capped at 5)
    for (int lane = 0; lane < 4; ++lane) {
        const auto& vehicles = intersection.getLane(lane).getVehicles();
        const size_t totalInLane = vehicles.size();
        const size_t displayCount = std::min(totalInLane, (size_t)5);

        for (size_t i = 0; i < displayCount; ++i) {
            const string type = vehicles[i]->getType();
            const bool horizontal = lane == 1 || lane == 3;
            const sf::Vector2f size = vehicleSizeFromType(type, horizontal);
            const sf::Vector2f position = laneQueuePosition(center, lane, i, size);
            drawVehicleSprite(window, type, lane, position, size, false, !isDayMode, font, hasFont);
        }

        // Show "+N more" if overflow
        if (totalInLane > 5 && hasFont) {
            const bool horizontal = lane == 1 || lane == 3;
            const sf::Vector2f size = vehicleSizeFromType("Car", horizontal);
            const sf::Vector2f overflowPos = laneQueuePosition(center, lane, 5, size);
            sf::Text overflowLabel(font, "+" + to_string(totalInLane - 5), 14);
            overflowLabel.setFillColor(sf::Color(241, 196, 15));
            overflowLabel.setPosition({overflowPos.x, overflowPos.y});
            window.draw(overflowLabel);
        }
    }

    // animated vehicles
    for (size_t i = 0; i < animatedVehicles.size(); ++i) {
        const AnimatedVehicleState& state = animatedVehicles[i];
        const bool horizontal = state.lane == 1 || state.lane == 3;
        const sf::Vector2f size = vehicleSizeFromType(state.type, horizontal);

        const sf::Vector2f start = laneStopLinePosition(center, state.lane, size, state.isPlayerCar);
        const sf::Vector2f end = laneExitPosition(center, state.lane, size, mapWidth, mapHeight);

        float t = state.elapsedSeconds / state.durationSeconds;
        t = std::clamp(t, 0.f, 1.f);
        t = t * t * (3.f - 2.f * t);
        const sf::Vector2f position = lerpVector(start, end, t);

        const bool emergencyBlink = state.isEmergency && (sin(glowTime * 20.f) > 0.f);
        drawVehicleSprite(window, state.type, state.lane, position, size, emergencyBlink, !isDayMode, font, hasFont);

        if (state.isEmergency) {
            sf::CircleShape aura(22.f);
            aura.setPosition({position.x + size.x * 0.5f - 22.f, position.y + size.y * 0.5f - 22.f});
            aura.setFillColor(sf::Color(255, 70, 70, 70));
            window.draw(aura);
        }
    }

    if (!hasFont) return;

    // right panel text
    auto drawText = [&](const string& value, float x, float y, unsigned int sz,
                        const sf::Color& color = sf::Color(230, 230, 230)) {
        sf::Text text(font, value, sz);
        text.setPosition({x, y});
        text.setFillColor(color);
        window.draw(text);
    };

    float textY = 14.f;
    const float panelX = 936.f;

    // Day/Night indicator
    string modeTag = isDayMode ? "[DAY]" : "[NIGHT]";
    sf::Color modeTagColor = isDayMode ? sf::Color(255, 220, 80) : sf::Color(100, 150, 255);
    drawText("SMART TRAFFIC SIM  " + modeTag, panelX, textY, 22, sf::Color(52, 152, 219));
    textY += 36.f;

    drawText("Ticks: " + to_string(simulationTicks), panelX, textY, 18, colText);
    textY += 24.f;
    drawText("Mode: " + string(simMode == SimMode::AUTO ? "AUTO" : "MANUAL"), panelX, textY, 18,
             simMode == SimMode::AUTO ? sf::Color(46, 204, 113) : sf::Color(241, 196, 15));
    textY += 24.f;
    drawText("Player fines: $" + to_string(playerVehicle->getFinesAccrued()), panelX, textY, 18, colText);
    textY += 24.f;
    drawText("Vehicles processed: " + to_string(Vehicle::totalVehiclesProcessed), panelX, textY, 18, colText);
    textY += 20.f;
    drawText("Cars:" + to_string(Vehicle::totalCars) +
             "  Buses:" + to_string(Vehicle::totalBuses) +
             "  Bikes:" + to_string(Vehicle::totalMotorcycles),
             panelX, textY, 16, colText);
    textY += 28.f;

    // Player lane indicator (small yellow square)
    sf::RectangleShape playerIcon({12.f, 8.f});
    playerIcon.setFillColor(sf::Color(244, 196, 48));
    playerIcon.setOutlineColor(sf::Color::Black);
    playerIcon.setOutlineThickness(1.f);
    playerIcon.setPosition({panelX, textY + 4.f});
    window.draw(playerIcon);
    drawText("  Selected: " + laneName(selectedLane), panelX, textY, 18, colText);
    textY += 24.f;

    drawText("Player: " + string(playerModeAccelerate ? "ACCELERATE" : "BRAKE"),
             panelX, textY, 18,
             playerModeAccelerate ? sf::Color(46, 204, 113) : sf::Color(241, 196, 15));
    textY += 28.f;

    drawText("Controls", panelX, textY, 20, sf::Color(241, 196, 15));
    textY += 24.f;
    drawText("1/Space : Step Signal",    panelX, textY, 15, colText); textY += 20.f;
    drawText("2       : Ambulance",      panelX, textY, 15, colText); textY += 20.f;
    drawText("3       : Drive Player",   panelX, textY, 15, colText); textY += 20.f;
    drawText("4       : Force Gridlock", panelX, textY, 15, colText); textY += 20.f;
    drawText("5/Esc   : End Simulation", panelX, textY, 15, colText); textY += 20.f;
    drawText("6       : Generate Report",panelX, textY, 15, sf::Color(46, 204, 113)); textY += 20.f;
    drawText("M       : AUTO/MANUAL",    panelX, textY, 15, colText); textY += 20.f;
    drawText("N       : Night/Day",      panelX, textY, 15, colText); textY += 20.f;
    drawText("L/R     : Select Lane",    panelX, textY, 15, colText); textY += 20.f;
    drawText("Up/Down : Accel/Brake",    panelX, textY, 15, colText); textY += 24.f;

    drawText("Recent Events", panelX, textY, 18, sf::Color(241, 196, 15));
    textY += 22.f;

    size_t start = eventLog.size() > 7 ? eventLog.size() - 7 : 0;
    for (size_t i = start; i < eventLog.size(); ++i) {
        drawText("- " + eventLog[i], panelX, textY, 14, colText);
        textY += 18.f;
    }
}

void SimulationEngine::advanceSimulation() {
    vector<string> events;
    intersection.advance(events);
    ++simulationTicks;

    for (int lane = 0; lane < 4; ++lane) {
        if (intersection.getSignalState(lane) != "Green") continue;
        const int laneCount = intersection.getLaneVehicleCount(lane);
        const int exitCount = std::min(laneCount, 2);
        for (int i = 0; i < exitCount; ++i) {
            Vehicle* v = intersection.popFrontVehicleForLane(lane);
            if (v == NULL) continue;
            float dur = v->getType() == "Motorcycle" ? 0.75f : 1.0f;
            dur += 0.2f * (float)i;
            pushAnimatedVehicle(v, v->getType(), lane, dur, false, false);
        }
    }

    for (size_t i = 0; i < events.size(); ++i) addEvent(events[i]);
}

void SimulationEngine::spawnAmbulance() {
    vector<string> events;
    intersection.spawnAmbulance(selectedLane, events);

    Vehicle* emergency = intersection.popFrontVehicleForLane(selectedLane);
    if (emergency != NULL) {
        pushAnimatedVehicle(emergency, emergency->getType(), selectedLane, 0.45f, true, false);
        addEvent("Emergency animation on " + laneName(selectedLane) + " lane.");
    }
    for (size_t i = 0; i < events.size(); ++i) addEvent(events[i]);
}

void SimulationEngine::drivePlayerCar() {
    string currentLight = intersection.getSignalState(selectedLane);
    try {
        if (playerModeAccelerate && currentLight == "Red")
            throw TrafficViolationException("Traffic violation: red-light acceleration detected.");

        if (!playerModeAccelerate) {
            addEvent("Player stopped safely at " + laneName(selectedLane) + " lane.");
        } else {
            playerVehicle->move(&intersection, selectedLane);
            pushAnimatedVehicle(NULL, "PlayerCar", selectedLane, 0.85f, false, true);
            addEvent("Player crossed " + laneName(selectedLane) + " lane.");
        }
    } catch (const TrafficViolationException& ex) {
        playerVehicle->addFine(500);
        addEvent(string(ex.what()) + " Fine: $500");
    }
}

void SimulationEngine::forceGridlock() {
    vector<string> events;
    intersection.forceGridlock(events);
    for (size_t i = 0; i < events.size(); ++i) addEvent(events[i]);
}

void SimulationEngine::generateReport() {
    ReportGenerator::writeReport(intersection, *playerVehicle, simulationTicks);
    addEvent("Report saved: traffic_report.txt");
}

void SimulationEngine::endSimulation() {
    generateReport();
    addEvent("Simulation ended. Total fines: $" + to_string(playerVehicle->getFinesAccrued()));
    running = false;
}

void SimulationEngine::run() {
    sf::RenderWindow window(sf::VideoMode({1400u, 860u}), "Smart Traffic Simulation System");
    window.setFramerateLimit(60);
    sf::Clock frameClock;

    sf::Font font;
    bool hasFont = false;
    const std::array<string, 4> fontCandidates = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/tahoma.ttf",
        "C:/Windows/Fonts/calibri.ttf"
    };
    for (size_t i = 0; i < fontCandidates.size(); ++i) {
        if (font.openFromFile(fontCandidates[i])) { hasFont = true; break; }
    }

    while (window.isOpen()) {
        float deltaSeconds = frameClock.restart().asSeconds();

        if (running) {
            spawnTimer += deltaSeconds;
            while (spawnTimer >= 2.0f) {
                spawnTimer -= 2.0f;
                vector<string> spawnEvents;
                intersection.spawnRandomTraffic(spawnEvents);
                addEvent("Traffic wave spawned.");
            }

            if (simMode == SimMode::AUTO) {
                autoTickTimer += deltaSeconds;
                if (autoTickTimer >= autoTickInterval) {
                    autoTickTimer = 0.f;
                    advanceSimulation();
                    autoTickInterval = 2.0f + (float)(rand() % 20) * 0.1f;
                }
            }

            // Pedestrian update
            pedestrianTimer += deltaSeconds;
            if (pedestrianTimer >= 1.5f) {
                pedestrianTimer = 0.f;
                for (int i = 0; i < 4; ++i)
                    pedestriansActive[i] = (intersection.getSignalState(i) == "Red");
            }

            updateAnimations(deltaSeconds);
            processGreenLaneFlow(deltaSeconds);
        }

        while (const optional<sf::Event> event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                if (running) endSimulation();
                window.close();
                continue;
            }

            if (const sf::Event::KeyPressed* kp = event->getIf<sf::Event::KeyPressed>()) {
                sf::Keyboard::Key key = kp->code;

                if (key == sf::Keyboard::Key::Num1 || key == sf::Keyboard::Key::Space)
                    advanceSimulation();
                else if (key == sf::Keyboard::Key::Num2)
                    spawnAmbulance();
                else if (key == sf::Keyboard::Key::Num3)
                    drivePlayerCar();
                else if (key == sf::Keyboard::Key::Num4)
                    forceGridlock();
                else if (key == sf::Keyboard::Key::Num5 || key == sf::Keyboard::Key::Escape) {
                    if (running) endSimulation();
                    window.close();
                }
                else if (key == sf::Keyboard::Key::Num6)
                    generateReport(); // generate report without ending
                else if (key == sf::Keyboard::Key::Left)
                    selectedLane = (selectedLane + 3) % 4;
                else if (key == sf::Keyboard::Key::Right)
                    selectedLane = (selectedLane + 1) % 4;
                else if (key == sf::Keyboard::Key::Up)
                    playerModeAccelerate = true;
                else if (key == sf::Keyboard::Key::Down)
                    playerModeAccelerate = false;
                else if (key == sf::Keyboard::Key::M) {
                    if (simMode == SimMode::MANUAL) {
                        simMode = SimMode::AUTO;
                        autoTickTimer = 0.f;
                        addEvent("AUTO mode: signals change automatically.");
                    } else {
                        simMode = SimMode::MANUAL;
                        autoTickTimer = 0.f;
                        addEvent("MANUAL mode: press Space to advance.");
                    }
                }
                else if (key == sf::Keyboard::Key::N) {
                    isDayMode = !isDayMode;
                    addEvent(isDayMode ? "Switched to Day mode." : "Switched to Night mode.");
                }
            }
        }

        window.clear(sf::Color(12, 16, 20));
        draw(window, font, hasFont);
        window.display();
    }
}