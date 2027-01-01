#include "Physics.h"
#include <cmath>

namespace Physics
{
    bool IsColliding(const Circle &a, const Circle &b, float dt, float &outTime)
    {
        // D = R -> The point of collision
        double R = static_cast<double>(a.r) + static_cast<double>(b.r);

        // Calculating relative speed | Vrel = Vb - Va
        double dVx = (static_cast<double>(b.velocity.x) - static_cast<double>(a.velocity.x)) * static_cast<double>(dt);
        double dVy = (static_cast<double>(b.velocity.y) - static_cast<double>(a.velocity.y)) * static_cast<double>(dt);

        // Vector from A to B | D = (dx, dy)
        double dx = static_cast<double>(b.position.x) - static_cast<double>(a.position.x);
        double dy = static_cast<double>(b.position.y) - static_cast<double>(a.position.y);

        // D(t) = D + V*t | D -> B relatively to A | V -> relative speed | D + V*t -> B relatively to A through t

        // D = R -> D(t) = R -> D(t)^2 = R^2 -> (D + V*t)^2 = R^2
        // ((dx, dy) + (dVx, dVy)*t)^2 = R ^2 -> (dx + dVx*t)^2 + (dy + dVy*t)^2 = R^2 ->
        // -> dx^2 + 2dx*dVx*t + dVx^2*t^2 + dy^2 + 2dy*dVy*t + dVy^2*t^2 = R^2
        // -> (dVx^2 + dVy^2)*t^2 + 2(dx * dVx + dy * dVy)*t + (dx^2 + dy^2 - R^2) = 0

        // A = dVx^2 + dVy^2 | B = 2(dx * dVx + dy * dVy) | C = (dx^2 + dy^2) - R^2
        // A = ΔPrel^2​ -> ΔPrel = Vrel*dt, which is relative displacement during timestep
        double distSq = dx * dx + dy * dy;

        double A = dVx * dVx + dVy * dVy;
        double B = 2.0 * (dx * dVx + dy * dVy);
        double C = distSq - (R * R);

        constexpr double contactSlop = 0.001;

        double innerLimit = R - contactSlop;
        double outerLimit = R + contactSlop;

        // (dx^2 + dy^2) = D^2 | D^2 - R^2 <= 0 | D^2 <= R^2 | D <= R ---> Circles collide
        if (distSq < innerLimit * innerLimit)
        {
            outTime = 0.0f;
            return true;
        }

        if (distSq <= outerLimit * outerLimit)
        {
            if (B < 0)
            {
                outTime = 0.0f;
                return true;
            }

            return false;
        }

        if (A == 0.0 || B >= 0.0)
            return false;

        double D = B * B - 4.0 * A * C;

        // No roots = No collision
        if (D < 0)
            return false;

        else if (D >= 0)
        {
            // t1 is entry point and t2 is exit point, for that reason I use t1
            double t = (2.0 * C) / (-B + std::sqrt(D));

            // t is the part of the current physics step where 0 is the start and 1 is the end
            // The step = 0.016s and if the t = 0.5 ---> 0.5 * 0.016s = 0.008s
            // Which means the collision happened 8 milliseconds after the start of the current physics step
            if (t >= 0.0 && t <= 1.0)
            {
                outTime = static_cast<float>(t);
                return true;
            }

            return false;
        }

        return false;
    }

    void PositionAfterMoving(Circle &a, float dt)
    {
        a.position += a.velocity * dt;
    }

    Vec2 NormalizedVector(const Vec2 &a, const Vec2 &b)
    {
        Vec2 V = b - a;

        return V.Normal();
    }

    float PenetrationDepth(const Circle &a, const Circle &b)
    {
        float D = (a.position - b.position).Length();
        float depth = (a.r + b.r) - D;
        return depth;
    }

    void CorrectPenetration(Circle &a, Circle &b)
    {
        float depth = PenetrationDepth(a, b);
        float invMassA = a.invMass();
        float invMassB = b.invMass();
        float totalInvMass = invMassA + invMassB;

        if (depth <= 0 || totalInvMass <= 0)
        {
            return;
        }

        Vec2 normal = NormalizedVector(a.position, b.position);

        if (normal.Length() <= 0)
            normal = {1, 0};

        float correctionA = depth * (invMassA / totalInvMass);
        float correctionB = depth * (invMassB / totalInvMass);

        a.position -= normal * correctionA;
        b.position += normal * correctionB;
    }

    float VelocityAlongNormal(const Circle &a, const Circle &b, const Vec2 &normal)
    {
        Vec2 relativeVelocity = b.velocity - a.velocity; // B relative to A
        float velocityAlongNormal = relativeVelocity.Dot(normal);

        return velocityAlongNormal;
    }

    Vec2 Impulse(const Circle &a, const Circle &b, const Vec2 &normal, const float vn, float e)
    {
        float totalInvMass = a.invMass() + b.invMass();
        if (totalInvMass <= 0)
            return {0, 0};

        float factor = -(1.0f + e) / totalInvMass;
        float impulse = vn * factor;

        return normal * impulse;
    }

    void HandleWallCollisions(Circle &a, float windowWidth, float windowHeight, float elasticity)
    {
        // Left wall
        if (a.position.x - a.r <= 0.0f)
        {
            a.position.x = a.r; // Return to the boundary
            if (a.velocity.x < 0)
                a.velocity.x *= -elasticity; // Reverse and dampen the velocity
        }
        // Right wall
        if (a.position.x + a.r >= windowWidth)
        {
            a.position.x = windowWidth - a.r;
            if (a.velocity.x > 0)
                a.velocity.x *= -elasticity;
        }
        // Top wall
        if (a.position.y - a.r <= 0.0f)
        {
            a.position.y = a.r;
            if (a.velocity.y < 0)
                a.velocity.y *= -elasticity;
        }
        // Bottom wall
        if (a.position.y + a.r >= windowHeight)
        {
            a.position.y = windowHeight - a.r;
            if (a.velocity.y > 0)
                a.velocity.y *= -elasticity;
        }
    }

    void AirResistance(Circle &a, float drag, float dt)
    {
        a.velocity *= std::exp(-(drag * dt));
    }
}