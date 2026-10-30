#pragma once

#ifndef GEO_OP_HPP
#define GEO_OP_HPP
#define _USE_MATH_DEFINES

#include <algorithm>
#include <cmath>
#include <string>

constexpr double R = 6378137.0;
constexpr double RAD_TO_DEG = 180.0 / M_PI;
constexpr double DEG_TO_RAD = M_PI / 180;
namespace motus {
struct Position {
    double lat;
    double lon;
};

struct GenericGeoObject {
    Position startPosition;
    Position targetPosition;
    Position position;
    double angularDistanceCovered = 0;
    double totalAngularDistance = 0;
    double bearing = 0;
    float speed = 0;
    std::string id;
    // methods for a GenericGeoObject
    virtual void onDestinationReach() { }
    virtual void onDestroy()
    {
        delete this;
    }
    GenericGeoObject* getPositionThis();
};

class GeoOp {
public:
    static double distance(double lt1, double ln1, double lt2, double ln2)
    {

        double dLat = (lt1 - lt2) * M_PI / 180;
        double dLong = (ln1 - ln2) * M_PI / 180;

        lt1 = (lt1)*M_PI / 180;
        lt2 = (lt2)*M_PI / 180;
        double result = pow(sin(dLat / 2), 2) + pow(sin(dLong / 2), 2) * cos(lt1) * cos(lt2);
        result = std::min(1.0, result);
        double result2 = 2 * asin(sqrt(result));
        result = R * result2;
        return result;
    }
    static double angularDistanceTo(const Position& from, const Position& to)
    {
        double lat1 = from.lat * DEG_TO_RAD;
        double lon1 = from.lon * DEG_TO_RAD;
        double lat2 = to.lat * DEG_TO_RAD;
        double lon2 = to.lon * DEG_TO_RAD;
        return (acos(sin(lat1) * sin(lat2) + cos(lat1) * cos(lat2) * cos(lon2 - lon1)));
    }

    Position destination(const Position& start, double bearing,
        double angularDistance)
    {
        double lat1 = start.lat * M_PI / 180.0;
        double lon1 = start.lon * M_PI / 180.0;
        double brng = bearing * M_PI / 180.0;

        double lat2 = std::asin(std::sin(lat1) * std::cos(angularDistance) + std::cos(lat1) * std::sin(angularDistance) * std::cos(brng));

        double lon2 = lon1 + std::atan2(std::sin(brng) * std::sin(angularDistance) * std::cos(lat1),

                          std::cos(angularDistance) - std::sin(lat1) * std::sin(lat2));

        lon2 = std::fmod(lon2 + 3.0 * M_PI, 2.0 * M_PI) - M_PI;

        return { lat2 * RAD_TO_DEG, lon2 * RAD_TO_DEG };
    }

    double bearingTo(const Position& from, const Position& to)
    {
        const double lat1 = from.lat * M_PI / 180.0;

        const double lat2 = to.lat * M_PI / 180.0;

        const double dLon = (to.lon - from.lon) * M_PI / 180.0;

        const double y = std::sin(dLon) * std::cos(lat2);

        const double x = std::cos(lat1) * std::sin(lat2) - std::sin(lat1) * std::cos(lat2) * std::cos(dLon);

        double bearing = std::atan2(y, x) * RAD_TO_DEG;

        return std::fmod(bearing + 360.0, 360.0);
    }

    // double angularDistanceTo(const Position& from, const Position& to)
    // {
    //     const double lat1 = from.lat * M_PI / 180.0;
    //
    //     const double lat2 = to.lat * M_PI / 180.0;
    //
    //     const double dLat = (to.lat - from.lat) * M_PI / 180.0;
    //
    //     const double dLon = (to.lon - from.lon) * M_PI / 180.0;
    //
    //     const double sinLat = std::sin(dLat / 2.0);
    //
    //     const double sinLon = std::sin(dLon / 2.0);
    //
    //     const double a = sinLat * sinLat + std::cos(lat1) * std::cos(lat2) * sinLon * sinLon;
    //
    //     return 2.0 * std::asin(std::sqrt(std::fmin(1.0, a)));
    // }

    void objectMove(GenericGeoObject& object)
    {
        double angularStep = object.speed / R;

        object.angularDistanceCovered += angularStep;

        if (object.angularDistanceCovered >= object.totalAngularDistance) {
            object.angularDistanceCovered = object.totalAngularDistance;
            object.position = object.targetPosition;
        }
    }

    Position getPosition(const GenericGeoObject& object)
    {
        return destination(object.startPosition, object.bearing,
            object.angularDistanceCovered);
    }
    // 1. Cross-track angular distance (in radians) from 'point' to the great circle path
    // defined by 'pathStart' and 'pathBearing' (in degrees).
    double crossTrackAngularDistance(const Position& pathStart, double pathBearing, const Position& point)
    {
        double d13 = angularDistanceTo(pathStart, point);
        double theta13 = pathBearing * M_PI / 180.0;
        double theta12 = bearingTo(pathStart, point) * M_PI / 180.0;

        double sinXtd = std::sin(d13) * std::sin(theta12 - theta13);
        return std::asin(std::clamp(sinXtd, -1.0, 1.0));
    }

    // 2. Along-track angular distance (in radians) from 'pathStart' to the orthogonal
    // projection of 'point' onto the great circle path. Positive = ahead, Negative = behind.
    double alongTrackAngularDistance(const Position& pathStart, double pathBearing, const Position& point)
    {
        double d13 = angularDistanceTo(pathStart, point);
        double xtd = crossTrackAngularDistance(pathStart, pathBearing, point);
        double theta13 = pathBearing * M_PI / 180.0;
        double theta12 = bearingTo(pathStart, point) * M_PI / 180.0;

        // Using atan2 to preserve sign (ahead vs behind pathStart)
        double y = std::sin(d13) * std::cos(theta12 - theta13);
        double x = std::cos(d13);
        return std::atan2(y, x);
    }

    // 3. Calculates the target position for Interceptor (Object B) to collide with
    // Object A covering the minimum distance.
    // Returns Object B's current position if interception is impossible before A reaches destination.
    Position getInterceptPosition(const GenericGeoObject& objectA,
        const GenericGeoObject& interceptorB,
        bool isNonLinear = false)
    {
        // Guard against stationary interceptor or invalid speeds
        if (interceptorB.speed <= 0.0f) {
            return interceptorB.position;
        }

        // Remaining angular distance for Object A to its destination
        double remDistA = objectA.totalAngularDistance - objectA.angularDistanceCovered;
        if (remDistA <= 0.0) {
            return interceptorB.position; // Object A already at destination
        }

        // Case 1: Non-linear path (Pure Pursuit)
        if (isNonLinear) {
            double distToA = angularDistanceTo(interceptorB.position, objectA.position);
            double timeRemA = remDistA / (objectA.speed / R);
            double timeNeededB = distToA / (interceptorB.speed / R);

            // If B cannot catch A before A finishes its path, do not move
            if (interceptorB.speed <= objectA.speed && distToA > 0.0) {
                return interceptorB.position;
            }
            if (timeNeededB > timeRemA) {
                return interceptorB.position;
            }
            return objectA.position;
        }

        // Case 2: Linear Great-Circle Path
        // Bearing of A's current velocity vector at A's current position
        double currentBearingA = bearingTo(objectA.position, objectA.targetPosition);

        // Compute cross-track and along-track angular distances relative to A's current position
        double xtd = std::abs(crossTrackAngularDistance(objectA.position, currentBearingA, interceptorB.position));
        double atd = alongTrackAngularDistance(objectA.position, currentBearingA, interceptorB.position);

        double vA = objectA.speed / R; // angular speed (rad/step)
        double vB = interceptorB.speed / R;

        // Check if perpendicular projection (x = atd) is ahead of A and reachable by B before A arrives
        // This is the absolute minimum distance from B to A's trajectory line.
        if (atd >= 0.0 && atd <= remDistA) {
            double timeA_to_proj = (vA > 0.0) ? (atd / vA) : std::numeric_limits<double>::infinity();
            double timeB_to_proj = xtd / vB;

            if (timeB_to_proj <= timeA_to_proj) {
                return destination(objectA.position, currentBearingA, atd);
            }
        }

        // If B cannot beat A to the perpendicular point (or if the perpendicular point is behind A),
        // we solve for the earliest simultaneous arrival point x > max(0, atd) where:
        // arccos(cos(xtd) * cos(x - atd)) / vB == x / vA
        auto timeDiff = [&](double x) {
            double cosDistB = std::clamp(std::cos(xtd) * std::cos(x - atd), -1.0, 1.0);
            double distB = std::acos(cosDistB);
            return (distB / vB) - (x / vA);
        };

        double low = std::max(0.0, atd);
        double high = remDistA;

        // If even at A's final destination B arrives too late, interception is impossible
        if (vA > 0.0 && timeDiff(high) > 0.0) {
            return interceptorB.position;
        }

        // Binary search for the exact collision point along A's remaining track
        for (int i = 0; i < 40; ++i) {
            double mid = 0.5 * (low + high);
            if (timeDiff(mid) > 0.0) {
                low = mid; // B is still too slow to reach 'mid' in time, look further ahead
            } else {
                high = mid; // B can reach 'mid' in time, try to minimize distance further
            }
        }

        double interceptAlongTrack = 0.5 * (low + high);
        return destination(objectA.position, currentBearingA, interceptAlongTrack);
    }
};
} // namespace motus
inline motus::GeoOp GEO;
inline motus::GenericGeoObject* motus::GenericGeoObject::getPositionThis()
{
    this->position = GEO.getPosition(*this);
    return this;
}
#endif // COORD_OPS_HPP
