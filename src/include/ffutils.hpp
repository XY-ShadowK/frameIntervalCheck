/*
time: 2026/10/31 23:08:51
*/
#pragma once
#ifndef _PTS_HPP_
#define _PTS_HPP_

#include "include/config.h"

#include <cinttypes>
#include <string>
#include <vector>
#include <utility>

using TypeDuration = int64_t;
using TypeFrameNumber = size_t;

enum class PTS_GET_WAY {
    CONTAINER = 0b1,
    SOFTWARE_DECODE = 0b10,
    HARDWARE_DECODE = 0b100
};

bool getPTSArray(std::vector<TypeDuration>& ptsArray, const std::string& filename
, const int opt = (int)PTS_GET_WAY::CONTAINER | (int)PTS_GET_WAY::SOFTWARE_DECODE | (int)PTS_GET_WAY::HARDWARE_DECODE
, const bool isVerbose = false);
std::pair<int, int> getTimeBase(const std::string& filename);

#endif