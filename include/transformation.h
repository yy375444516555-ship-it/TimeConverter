#pragma once

#include <Eigen/Dense>
#include <Eigen/Geometry>
#include <utility>

struct transformation {
    Eigen::Vector3d dR = Eigen::Vector3d::Zero();            // Смещение начала координат
    Eigen::Vector3d dV = Eigen::Vector3d::Zero();            // Переносная скорость
    Eigen::Quaterniond Q = Eigen::Quaterniond::Identity(); // Поворот системы координат
    Eigen::Vector3d w = Eigen::Vector3d::Zero();             // Угловая скорость вращения

    // Переводит положение объекта из одной СК в другую,
    // учитывая поворот и смещение начала координат.
    Eigen::Vector3d operator()(const Eigen::Vector3d& r) const;

    // Переводит положение и скорость объекта из одной СК в другую,
    // учитывая смещение, поворот и вращение системы координат.
    std::pair<Eigen::Vector3d, Eigen::Vector3d> operator()(
        const Eigen::Vector3d& r, 
        const Eigen::Vector3d& v) const;

    // Объединяет два последовательных перехода между СК в один:
    // сначала текущее преобразование, затем other.
    // Изменяет текущий объект.
    transformation& operator*=(const transformation& other);

    // Объединяет два последовательных перехода между СК в один.
    // Возвращает новое преобразование, не изменяя исходные.
    transformation operator*(const transformation& other) const;

    // Меняет направление перехода между СК: из A -> B в B -> A.
    // Изменяет текущий объект.
    void inverse();

    // Возвращает преобразование из СК B в СК A,
    // если текущее преобразование переводит из A в B.
    // Не изменяет текущий объект.
    transformation inversed() const;
};