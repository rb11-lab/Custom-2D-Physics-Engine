#include <iostream>
#include "Circle.h"
#include "World.h"

int main()
{
    World world;
    world.drag = 0.0f;

    Circle a{};
    a.position = {100.0f, 100.0f};
    a.velocity = {500.0f, 0.0f};
    a.r = 1.0f;
    a.mass = 1.0f;

    Circle b{};
    b.position = {110.0f, 100.0f};
    b.velocity = {-500.0f, 0.0f};
    b.r = 1.0f;
    b.mass = 1.0f;

    world.AddCircle(a);
    world.AddCircle(b);

    constexpr float dt = 0.016f;
    world.Update(dt);

    const Circle &resA = world.circles[0];
    const Circle &resB = world.circles[1];

    std::cout << "A -> pos: (" << resA.position.x << ", " << resA.position.y << ")"
              << " | vel: (" << resA.velocity.x << ", " << resA.velocity.y << ")\n";
    std::cout << "B -> pos: (" << resB.position.x << ", " << resB.position.y << ")"
              << " | vel: (" << resB.velocity.x << ", " << resB.velocity.y << ")\n";

    return 0;
}