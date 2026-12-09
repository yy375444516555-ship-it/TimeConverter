#pragma once

class GOST4401_81 {
public:
    static void find_bounds(double height, int& idx_left, int& idx_right); //находит индексы двух соседних элементов массива высот

    static double loge_linear_segment(double x0, double x1, double f0, double f1, double p);

    double getDensity(double height) const;
};