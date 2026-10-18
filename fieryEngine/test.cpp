#include "GeoOp.hpp"
#include <fstream>
#include <iomanip>
#include <iostream>

// Step an object forward by dt seconds
void stepObject(motus::GeoOp& geo, motus::GenericGeoObject& obj, double dt)
{
    if (obj.angularDistanceCovered >= obj.totalAngularDistance) {
        return; // Already reached destination
    }

    double angularStep = (obj.speed * dt) / R;
    obj.angularDistanceCovered += angularStep;

    if (obj.angularDistanceCovered >= obj.totalAngularDistance) {
        obj.angularDistanceCovered = obj.totalAngularDistance;
        obj.position = obj.targetPosition;
    } else {
        obj.position = geo.getPosition(obj);
    }
}

int main()
{
    motus::GeoOp geo;

    // --- Scenario Setup ---
    // Object A: Starts at (0, 0), moving North (bearing 0) for 100m at 6 m/s
    motus::GenericGeoObject objectA;
    objectA.id = "Target_A";
    objectA.startPosition = { 13.0, 54.0 };
    objectA.position = objectA.startPosition;
    objectA.bearing = 0.0;
    objectA.speed = 6.0f;
    objectA.totalAngularDistance = 100000.0 / R;
    objectA.angularDistanceCovered = 0.0;
    objectA.targetPosition = geo.destination(objectA.startPosition, objectA.bearing, objectA.totalAngularDistance);

    // Interceptor B: Starts 50m Due East (bearing 90) at 10 m/s
    motus::GenericGeoObject interceptorB;
    interceptorB.id = "Interceptor_B";
    interceptorB.startPosition = geo.destination(objectA.startPosition, 90.0, 5000.0 / R);
    interceptorB.position = interceptorB.startPosition;
    interceptorB.speed = 100.0f;
    interceptorB.angularDistanceCovered = 0.0;

    // --- Compute Intercept Target Point ---
    motus::Position interceptTarget = geo.getInterceptPosition(objectA, interceptorB);

    // Check if reachable
    if (interceptTarget.lat == interceptorB.position.lat && interceptTarget.lon == interceptorB.position.lon) {
        std::cout << "Target cannot be intercepted before it reaches destination. Interceptor stays idle.\n";
        return 0;
    }

    // Configure Interceptor B to travel toward the intercept point
    interceptorB.targetPosition = interceptTarget;
    interceptorB.bearing = geo.bearingTo(interceptorB.startPosition, interceptTarget);
    interceptorB.totalAngularDistance = geo.angularDistanceTo(interceptorB.startPosition, interceptTarget);

    // --- Simulation Settings ---
    double dt = 0.25; // 0.25 second time resolution
    double currentTime = 0.0;
    double collisionThreshold = 0.2; // 20 cm collision distance threshold

    std::ofstream csvFile("trajectory.csv");
    csvFile << "Time,A_Lat,A_Lon,B_Lat,B_Lon,Distance_Between_Meters\n";

    std::cout << std::fixed << std::setprecision(7);
    std::cout << "Time(s) | Target A (Lat, Lon)        | Interceptor B (Lat, Lon)   | Separation (m)\n";
    std::cout << "----------------------------------------------------------------------------------\n";

    bool intercepted = false;

    while (currentTime <= 15.0) {
        // Measure real-time distance between A and B
        double separationDist = geo.distance(objectA.position.lat, objectA.position.lon,
            interceptorB.position.lat, interceptorB.position.lon);

        // Print to console
        std::cout << std::setw(6) << std::setprecision(2) << currentTime << "s | "
                  << std::setprecision(6) << objectA.position.lat << ", " << objectA.position.lon << " | "
                  << interceptorB.position.lat << ", " << interceptorB.position.lon << " | "
                  << std::setprecision(3) << separationDist << " m\n";

        // Write to CSV
        csvFile << currentTime << ","
                << objectA.position.lat << "," << objectA.position.lon << ","
                << interceptorB.position.lat << "," << interceptorB.position.lon << ","
                << separationDist << "\n";

        // Check for collision
        if (separationDist <= collisionThreshold) {
            std::cout << "----------------------------------------------------------------------------------\n";
            std::cout << ">>> COLLISION CONFIRMED at t = " << currentTime << " s <<<\n";
            std::cout << "Collision Coordinates: (" << objectA.position.lat << ", " << objectA.position.lon << ")\n";
            intercepted = true;
            break;
        }

        // Check if A reached destination without intercept
        if (objectA.angularDistanceCovered >= objectA.totalAngularDistance) {
            std::cout << "Target A reached its final destination before intercept.\n";
            break;
        }

        // Advance simulation
        stepObject(geo, objectA, dt);
        stepObject(geo, interceptorB, dt);
        currentTime += dt;
    }

    csvFile.close();
    std::cout << "\nTrajectory log saved to 'trajectory.csv'.\n";
    return 0;
}
