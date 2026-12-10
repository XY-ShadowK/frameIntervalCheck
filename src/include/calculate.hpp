/*
time: 2026/11/1 14:39:06
*/
#pragma once
#ifndef _CALCULATE_HPP_
#define _CALCULATE_HPP_

#include "include/config.h"

#include <vector>
#include <cinttypes>
#include <cstddef>

#include "include/VectorView.hpp"

using TypeFrameInterval = size_t;
using TypeFrameIntervalNumber = size_t;

enum class TOLERATED_DEVIATION_GET_WAY {
    FIXED = 0b1,
    IQR_CALCULATE = 0b10,
    MAD_CALCULATE = 0b100
};

typedef struct tResultBase {
    TypeFrameInterval base;
    TypeFrameInterval minn;
    TypeFrameInterval maxn;
    TypeFrameIntervalNumber numOutlierLeft;
    TypeFrameIntervalNumber numOutlierRight;
}ResultBase;

ResultBase findBase(const VectorView<TypeFrameInterval>& sumDisplacementArray, const long double& coefficient = 0.2L
, const int opt = (int)TOLERATED_DEVIATION_GET_WAY::FIXED
, const bool isVerbose = false);
bool testPreProcess(const VectorView<TypeFrameInterval>& sumDisplacementArray);

#endif