#include <cassert>
#include <cmath>
#include <iostream>
#include "Circle.h"
#include "Physics.h"
#include "World.h"

#if defined(NDEBUG)
#error "physics_tests must be built with assertions enabled (NDEBUG is defined)"
#endif

void TestTimeOfImpact()
{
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

    float dt = 0.016f;
    float collisionTime = 0.0f;

    bool hit = Physics::IsColliding(a, b, dt, collisionTime);

    assert(hit);
    assert(std::fabs(collisionTime - 0.5f) <= 0.00001f);
}

void TestHighSpeedCollision()
{
    World world;
    world.drag = 0.0f; // отключаем сопротивление воздуха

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

    float dt = 0.016f;
    world.Update(dt);

    const Circle &resA = world.circles[0];
    const Circle &resB = world.circles[1];

    // Скорости после отскока
    assert(std::fabs(resA.velocity.x - (-490.0f)) <= 0.001f);
    assert(std::fabs(resB.velocity.x - 490.0f) <= 0.001f);

    // Позиции в конце шага
    assert(std::fabs(resA.position.x - 100.08f) <= 0.001f);
    assert(std::fabs(resB.position.x - 109.92f) <= 0.001f);

    // Отсутствие проникновения
    assert(Physics::PenetrationDepth(resA, resB) <= 0.001f);

    // Время симуляции и состояние solver
    assert(std::fabs(world.simulationTime - 0.016f) <= 0.00001f);
    assert(world.solverLimitHits == 0);
    assert(std::fabs(world.lastUnprocessedTime) <= 0.00001);
}

void TestMomentumAndEnergy()
{
    World world;
    world.drag = 0.0f;

    Circle a{};
    a.position = {100.0f, 100.0f};
    a.velocity = {100.0f, 0.0f};
    a.r = 1.0f;
    a.mass = 2.0f;

    Circle b{};
    b.position = {104.0f, 100.0f};
    b.velocity = {0.0f, 0.0f};
    b.r = 1.0f;
    b.mass = 1.0f;

    world.AddCircle(a);
    world.AddCircle(b);

    // Импульс и энергия ДО столкновения
    const Circle &initA = world.circles[0];
    const Circle &initB = world.circles[1];

    float pBefore = initA.mass * initA.velocity.x + initB.mass * initB.velocity.x;
    float vASqBefore = initA.velocity.x * initA.velocity.x + initA.velocity.y * initA.velocity.y;
    float vBSqBefore = initB.velocity.x * initB.velocity.x + initB.velocity.y * initB.velocity.y;
    float eBefore = 0.5f * initA.mass * vASqBefore + 0.5f * initB.mass * vBSqBefore;

    assert(std::fabs(pBefore - 200.0f) <= 0.01f);
    assert(std::fabs(eBefore - 10000.0f) <= 0.1f);

    // Один шаг симуляции
    float dt = 0.04f;
    world.Update(dt);

    // Импульс и энергия ПОСЛЕ столкновения
    const Circle &resA = world.circles[0];
    const Circle &resB = world.circles[1];

    assert(std::fabs(resA.velocity.x - 34.0f) <= 0.001f);
    assert(std::fabs(resB.velocity.x - 132.0f) <= 0.001f);

    float pAfter = resA.mass * resA.velocity.x + resB.mass * resB.velocity.x;
    float vASqAfter = resA.velocity.x * resA.velocity.x + resA.velocity.y * resA.velocity.y;
    float vBSqAfter = resB.velocity.x * resB.velocity.x + resB.velocity.y * resB.velocity.y;
    float eAfter = 0.5f * resA.mass * vASqAfter + 0.5f * resB.mass * vBSqAfter;
    float energyLoss = eBefore - eAfter;

    assert(std::fabs(pAfter - 200.0f) <= 0.01f);
    assert(std::fabs(eAfter - 9868.0f) <= 0.1f);
    assert(std::fabs(energyLoss - 132.0f) <= 0.1f);

    // Проверка встроенной диагностики движка
    assert(std::fabs(world.totalEnergy - eAfter) <= 0.1f);
}

void TestPositionCorrection()
{
    World world;
    world.drag = 0.0f;

    Circle a{};
    a.position = {100.0f, 100.0f};
    a.velocity = {0.0f, 0.0f};
    a.r = 3.0f;
    a.mass = 2.0f;

    Circle b{};
    b.position = {104.0f, 100.0f};
    b.velocity = {0.0f, 0.0f};
    b.r = 3.0f;
    b.mass = 1.0f;

    world.AddCircle(a);
    world.AddCircle(b);

    // 1. Начальная глубина проникновения
    float initialDepth = Physics::PenetrationDepth(world.circles[0], world.circles[1]);
    assert(std::fabs(initialDepth - 2.0f) <= 0.001f);

    // 2. Один шаг симуляции
    float dt = 0.016f;
    world.Update(dt);

    const Circle &resA = world.circles[0];
    const Circle &resB = world.circles[1];

    // 3. Конечные позиции после коррекции (допуск 0.001)
    assert(std::fabs(resA.position.x - 99.333333f) <= 0.001f);
    assert(std::fabs(resB.position.x - 105.333333f) <= 0.001f);

    // 4. Расстояние между центрами и отсутствие проникновения
    float finalDistance = (resB.position - resA.position).Length();
    assert(std::fabs(finalDistance - 6.0f) <= 0.001f);
    assert(Physics::PenetrationDepth(resA, resB) <= 0.001f);

    // 5. Скорости должны остаться нулевыми
    assert(std::fabs(resA.velocity.x) <= 0.001f);
    assert(std::fabs(resA.velocity.y) <= 0.001f);
    assert(std::fabs(resB.velocity.x) <= 0.001f);
    assert(std::fabs(resB.velocity.y) <= 0.001f);

    // 6. Solver завершил шаг без достижения лимита и необработанного времени
    assert(world.solverLimitHits == 0);
    assert(std::fabs(world.lastUnprocessedTime) <= 0.00001);
}

void TestMultipleCollisions()
{
    World world;
    world.drag = 0.0f;

    Circle a{};
    a.position = {100.0f, 100.0f};
    a.velocity = {100.0f, 0.0f};
    a.r = 1.0f;
    a.mass = 1.0f;

    Circle b{};
    b.position = {104.0f, 100.0f};
    b.velocity = {0.0f, 0.0f};
    b.r = 1.0f;
    b.mass = 1.0f;

    Circle c{};
    c.position = {108.0f, 100.0f};
    c.velocity = {0.0f, 0.0f};
    c.r = 1.0f;
    c.mass = 1.0f;

    world.AddCircle(a);
    world.AddCircle(b);
    world.AddCircle(c);

    // Один шаг симуляции
    float dt = 0.06f;
    world.Update(dt);

    const Circle &resA = world.circles[0];
    const Circle &resB = world.circles[1];
    const Circle &resC = world.circles[2];

    // Конечные скорости (допуск 0.001)
    assert(std::fabs(resA.velocity.x - 1.0f) <= 0.001f);
    assert(std::fabs(resB.velocity.x - 0.99f) <= 0.001f);
    assert(std::fabs(resC.velocity.x - 98.01f) <= 0.001f);

    // Конечные позиции (допуск 0.001)
    assert(std::fabs(resA.position.x - 102.04f) <= 0.001f);
    assert(std::fabs(resB.position.x - 106.0196f) <= 0.001f);
    assert(std::fabs(resC.position.x - 109.9404f) <= 0.001f);

    // Сохранение суммарного импульса (допуск 0.001)
    float totalMomentum = resA.mass * resA.velocity.x +
                          resB.mass * resB.velocity.x +
                          resC.mass * resC.velocity.x;
    assert(std::fabs(totalMomentum - 100.0f) <= 0.001f);

    // Отсутствие проникновения между всеми парами окружностей
    assert(Physics::PenetrationDepth(resA, resB) <= 0.001f);
    assert(Physics::PenetrationDepth(resB, resC) <= 0.001f);
    assert(Physics::PenetrationDepth(resA, resC) <= 0.001f);

    // Завершение полного timestep и состояние solver
    assert(std::fabs(world.simulationTime - 0.06f) <= 0.00001f);
    assert(world.lastSolverIterations == 3);
    assert(world.solverLimitHits == 0);
    assert(std::fabs(world.lastUnprocessedTime) <= 0.00001);
}

void TestSolverStability()
{
    World world;
    world.drag = 0.0f; // при желании можно оставить небольшое затухание, но без него нагрузка выше

    constexpr float worldWidth = 800.0f;
    constexpr float worldHeight = 600.0f;
    constexpr int gridCols = 6;
    constexpr int gridRows = 6;
    constexpr float radius = 10.0f;
    constexpr float mass = 1.0f;

    // Размещаем 36 окружностей в детерминированной сетке 6x6
    float spacingX = worldWidth / (gridCols + 1);
    float spacingY = worldHeight / (gridRows + 1);

    for (int row = 0; row < gridRows; ++row)
    {
        for (int col = 0; col < gridCols; ++col)
        {
            int idx = row * gridCols + col;

            Circle c{};
            c.r = radius;
            c.mass = mass;
            c.position = {
                spacingX * (col + 1),
                spacingY * (row + 1)};

            // Воспроизводимые разные скорости для активных столкновений
            float dirX = ((col + row) % 2 == 0) ? 1.0f : -1.0f;
            float dirY = (row % 2 == 0) ? 1.0f : -1.0f;
            float speedX = 120.0f + static_cast<float>((idx * 17) % 150);
            float speedY = 90.0f + static_cast<float>((idx * 23) % 140);

            c.velocity = {dirX * speedX, dirY * speedY};

            world.AddCircle(c);
        }
    }

    constexpr float dt = 1.0f / 60.0f;
    constexpr int totalSteps = 600; // 10 секунд симуляции

    float maxPenetration = 0.0f;
    int maxIterations = 0;

    for (int step = 0; step < totalSteps; ++step)
    {
        world.Update(dt);

        // Обновляем максимальное количество итераций за шаг
        if (world.lastSolverIterations > maxIterations)
        {
            maxIterations = world.lastSolverIterations;
        }

        // Проверяем состояние каждой окружности
        for (size_t i = 0; i < world.circles.size(); ++i)
        {
            const Circle &c = world.circles[i];

            // 1. Все координаты и скорости конечны
            assert(std::isfinite(c.position.x));
            assert(std::isfinite(c.position.y));
            assert(std::isfinite(c.velocity.x));
            assert(std::isfinite(c.velocity.y));

            // 2. Границы мира (с небольшим допуском на погрешность float)
            constexpr float wallEps = 0.01f;
            assert(c.position.x - c.r >= -wallEps);
            assert(c.position.x + c.r <= worldWidth + wallEps);
            assert(c.position.y - c.r >= -wallEps);
            assert(c.position.y + c.r <= worldHeight + wallEps);

            // Измеряем максимальную глубину проникновения между парами
            for (size_t j = i + 1; j < world.circles.size(); ++j)
            {
                float depth = Physics::PenetrationDepth(c, world.circles[j]);
                if (depth > maxPenetration)
                {
                    maxPenetration = depth;
                }
            }
        }

        // 3. Суммарная кинетическая энергия конечна и неотрицательна
        assert(std::isfinite(world.totalEnergy));
        assert(world.totalEnergy >= 0.0f);
    }

    std::cout << "--- Solver Stability Metrics ---\n";
    std::cout << "Requested time:    " << (dt * totalSteps) << " s\n";
    std::cout << "Actual sim time:   " << world.simulationTime << " s\n";
    std::cout << "Solver limit hits: " << world.solverLimitHits << "\n";
    std::cout << "Max penetration:   " << maxPenetration << "\n";
    std::cout << "Max iterations:    " << maxIterations << "\n";
    std::cout << "--------------------------------\n";
}

int main()
{
    TestTimeOfImpact();
    std::cout << "TestTimeOfImpact PASSED\n";

    TestHighSpeedCollision();
    std::cout << "TestHighSpeedCollision PASSED\n";

    TestMomentumAndEnergy();
    std::cout << "TestMomentumAndEnergy PASSED\n";

    TestPositionCorrection();
    std::cout << "TestPositionCorrection PASSED\n";

    TestMultipleCollisions();
    std::cout << "TestMultipleCollisions PASSED\n";

    TestSolverStability();
    std::cout << "TestSolverStability PASSED\n";

    return 0;
}
