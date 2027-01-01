#pragma once
#include <vector>
#include <cmath>
#include "Circle.h"
#include "Physics.h"

class World {
public:
    std::vector<Circle> circles;
    float simulationTime = 0.0f;
    float totalEnergy = 0.0f;
    int lastSolverIterations = 0;
    float lastUnprocessedTime = 0.0f;
    int solverLimitHits = 0;
    float drag = 0.05f;
    float width = 800.0f;
    float height = 600.0f;

    World(float w = 800.0f, float h = 600.0f) : width(w), height(h) {}

    // Adding a new circle to the world
    void AddCircle(const Circle& circle) {
        circles.push_back(circle);
    }

    // Physics update method for one frame (dt)
    void Update(float dt) {
        float remainingTime = dt;

        constexpr float epsilon = 0.000001f;
        constexpr int maxIterations = 32;
        int iterations = 0;

        while((remainingTime > epsilon) && (iterations < maxIterations)) {
            iterations += 1;
            float earliestTime = 2.0f;
            size_t collisionIndexA = 0;
            size_t collisionIndexB = 0;

            // N-body collision resolution (checking every unique pair)
            for (size_t indexA = 0; indexA < circles.size(); ++indexA) {
                for (size_t indexB = indexA + 1; indexB < circles.size(); ++indexB) {
                    Circle& a = circles[indexA];
                    Circle& b = circles[indexB];

                    float collisionTime;

                    if (a.invMass() + b.invMass() == 0) continue;

                    if (Physics::IsColliding(a, b, remainingTime, collisionTime))
                    {
                        // Calculating earliest collision time and saving index of each object
                        if (collisionTime < earliestTime) {
                            earliestTime = collisionTime;
                            collisionIndexA = indexA;
                            collisionIndexB = indexB;
                        }
                    }
                }
            }

            float momentTime = (earliestTime <= 1.0f) ? remainingTime * earliestTime : remainingTime;

            // Moving all circles, handling wall collisions, and air resistance
            for (auto& circle : circles) {
                Physics::PositionAfterMoving(circle, momentTime);
            }

            if (earliestTime <= 1.0f) {
                Circle& a = circles[collisionIndexA];
                Circle& b = circles[collisionIndexB];

                Physics::CorrectPenetration(a, b);

                // If there was collision calculate accurate impulse
                Vec2 normal = Physics::NormalizedVector(a.position, b.position);
                float velocityAlongNormal = Physics::VelocityAlongNormal(a, b, normal);

                // If they are moving closer, impulse should be applied
                if (velocityAlongNormal < 0) {
                    Vec2 J = Physics::Impulse(a, b, normal, velocityAlongNormal, 0.98f);
                    a.velocity -= J * a.invMass();
                    b.velocity += J * b.invMass();
                }
            }

            remainingTime -= momentTime;
        }

        if (iterations == maxIterations && remainingTime > epsilon) {
            solverLimitHits += 1;
        }

        float processedTime = dt - remainingTime;

        simulationTime += processedTime;
        lastSolverIterations = iterations;
        lastUnprocessedTime = remainingTime;

        for (auto& circle : circles) {
            Physics::HandleWallCollisions(circle, width, height, 0.95f);
            Physics::AirResistance(circle, drag, processedTime);
        }

        // Calculating total kinetic energy at the end of the frame
        totalEnergy = 0.0f;
        for (const auto& c : circles) {
            float vSq = c.velocity.x * c.velocity.x + c.velocity.y * c.velocity.y;
            totalEnergy += 0.5f * c.mass * vSq;
        }
    }
};