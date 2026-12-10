#include "include/calculate.hpp"

#include <cstdio>
#include <algorithm>
#include <functional>
#include <map>

using std::vector;
using std::sort;

static vector<TypeFrameInterval> displacementArray;
static vector<TypeFrameInterval> sortedUniqueDisplacementArray;
static vector<TypeFrameInterval> sumSortedDisplacementArray;
static vector<TypeFrameIntervalNumber> sumNumUniqueDisplacementArray;

static bool checkOutlierBaseGreaterThanDeviation(const TypeFrameInterval& base, const TypeFrameInterval& value, const TypeFrameInterval& deviation) {
    return base > value && base > value + deviation;
}
static bool checkOutlierBaseLessThanDeviation(const TypeFrameInterval& base, const TypeFrameInterval& value, const TypeFrameInterval& deviation) {
    return checkOutlierBaseGreaterThanDeviation(value, base, deviation);
}

static void initDisplacements(const TypeFrameIntervalNumber& length) {
    sortedUniqueDisplacementArray.clear();
    sumSortedDisplacementArray.clear();
    sumNumUniqueDisplacementArray.clear();
    if(displacementArray.capacity() < length) {
        displacementArray.clear();
        displacementArray.resize(length);
        sortedUniqueDisplacementArray.reserve(length + 2);
        sumSortedDisplacementArray.reserve(length + 2);
        sumNumUniqueDisplacementArray.reserve(length + 2);
    }
}

template<typename T, typename = std::enable_if_t<std::is_integral_v<T>>>
T getMidInRange(const vector<T>& sortedArray, const TypeFrameIntervalNumber& indexLeft, const TypeFrameIntervalNumber& lengthRight) {
    TypeFrameIntervalNumber length = lengthRight - indexLeft;
    if(length & 1)
        return sortedArray[indexLeft + (length >> 1)];
    else {
        T temp = sortedArray[indexLeft + (length >> 1)] + sortedArray[indexLeft + (length >> 1) - 1];
        return temp / 2 + temp % 2;
    }
}

static TypeFrameInterval preProcess(const VectorView<TypeFrameInterval>& sumDisplacementArray) {
    const TypeFrameIntervalNumber length = sumDisplacementArray.size() - 1;
    initDisplacements(length);
    for(TypeFrameIntervalNumber i = 0;i < length;i ++)
        displacementArray[i] = sumDisplacementArray[i + 1] - sumDisplacementArray[i];
    // 不用end()，旧元素不一定删了
    sort(displacementArray.begin(), displacementArray.begin() + length);
    TypeFrameIntervalNumber numDifferent = 1;
    sortedUniqueDisplacementArray.emplace_back(0);
    sortedUniqueDisplacementArray.emplace_back(displacementArray[0]);
    sumSortedDisplacementArray.resize(2, 0);
    sumNumUniqueDisplacementArray.emplace_back(0);
    sumNumUniqueDisplacementArray.emplace_back(1);
    for(TypeFrameIntervalNumber i = 1;i < length;i ++) {
        if(sortedUniqueDisplacementArray[numDifferent] == displacementArray[i]) {
            sumNumUniqueDisplacementArray[numDifferent] ++;
            continue;
        }
        sumSortedDisplacementArray[numDifferent] += sortedUniqueDisplacementArray[numDifferent] * sumNumUniqueDisplacementArray[numDifferent];
        sumNumUniqueDisplacementArray[numDifferent] += sumNumUniqueDisplacementArray[numDifferent - 1];
        sortedUniqueDisplacementArray.emplace_back(displacementArray[i]);
        sumSortedDisplacementArray.emplace_back(sumSortedDisplacementArray[numDifferent]);
        sumNumUniqueDisplacementArray.emplace_back(1);
        numDifferent ++;
    }
    sumSortedDisplacementArray[numDifferent] += sortedUniqueDisplacementArray[numDifferent] * sumNumUniqueDisplacementArray[numDifferent];
    sumNumUniqueDisplacementArray[numDifferent] += sumNumUniqueDisplacementArray[numDifferent - 1];
    sumNumUniqueDisplacementArray.emplace_back(sumNumUniqueDisplacementArray[numDifferent]);
    return getMidInRange(displacementArray, 0, length);
}

ResultBase iterateBase(const TypeFrameInterval& initialBase
, TypeFrameInterval (*getNextDeviation)(const TypeFrameInterval&, const TypeFrameIntervalNumber&, const TypeFrameIntervalNumber&)
, bool (*checkOutlierLeft)(const TypeFrameInterval&, const TypeFrameInterval&, const TypeFrameInterval&)
, bool (*checkOutlierRight)(const TypeFrameInterval&, const TypeFrameInterval&, const TypeFrameInterval&)
, const bool isVerbose = false) {
    TypeFrameInterval base = initialBase, valueDeviation;
    TypeFrameIntervalNumber indexUniqueLeft = 1, lengthUniqueRight = sumSortedDisplacementArray.size(), lastIndexUniqueLeft, lastLengthUniqueRight;
    while(indexUniqueLeft < lengthUniqueRight) {
        lastIndexUniqueLeft = indexUniqueLeft;
        lastLengthUniqueRight = lengthUniqueRight;
        valueDeviation = getNextDeviation(base, indexUniqueLeft, lengthUniqueRight);
        if(isVerbose)
            printf("base = %" PRIu64 ", deviation = %" PRIu64 ", left = %" PRIu64 " | %" PRIu64 ", right = %" PRIu64 " | %" PRIu64 "\n", base, valueDeviation, indexUniqueLeft, sortedUniqueDisplacementArray[indexUniqueLeft], lengthUniqueRight, sortedUniqueDisplacementArray[lengthUniqueRight - 1]);
        while(checkOutlierLeft(base, sortedUniqueDisplacementArray[indexUniqueLeft], valueDeviation))
            indexUniqueLeft ++;
        while(checkOutlierRight(base, sortedUniqueDisplacementArray[lengthUniqueRight - 1], valueDeviation))
            lengthUniqueRight --;
        // 不能提到while条件处，需要的是无剔除的base，而不是无剔除后再算出来的base
        if(indexUniqueLeft == lastIndexUniqueLeft && lengthUniqueRight == lastLengthUniqueRight)
            break;
        // 相信编译器的优化OVO
        base = (TypeFrameInterval)(
            (sumSortedDisplacementArray[lengthUniqueRight - 1] - sumSortedDisplacementArray[indexUniqueLeft - 1])
            / (long double)(sumNumUniqueDisplacementArray[lengthUniqueRight - 1] - sumNumUniqueDisplacementArray[indexUniqueLeft - 1])
            + 0.5L
        );
    }
    return {
        base,
        sortedUniqueDisplacementArray[1],
        *sortedUniqueDisplacementArray.rbegin(),
        sumNumUniqueDisplacementArray[indexUniqueLeft - 1],
        *sumNumUniqueDisplacementArray.rbegin() - sumNumUniqueDisplacementArray[lengthUniqueRight - 1]
    };
}

ResultBase findBaseFixed(const TypeFrameInterval& initialBase, const long double& coefficient
, const bool isVerbose = false) {
    if(isVerbose)
        printf("using fixed tolerated deviation rate %Lf to calculate base:\n", coefficient);
    static std::function<TypeFrameInterval(const TypeFrameInterval&)> getDeviationFixedCoefficient;
    getDeviationFixedCoefficient = [&coefficient](const TypeFrameInterval& lastBase) {
        return (TypeFrameInterval)(lastBase * coefficient + 0.5L);
    };
    static auto getDeviationFixed = [](const TypeFrameInterval& lastBase, const TypeFrameIntervalNumber& indexUniqueLeft, const TypeFrameIntervalNumber& lengthUniqueRight) {
        return getDeviationFixedCoefficient(lastBase);
    };
    return iterateBase(initialBase, getDeviationFixed, checkOutlierBaseGreaterThanDeviation, checkOutlierBaseLessThanDeviation, isVerbose);
}

ResultBase findBaseIQR(const TypeFrameInterval& initialBase, const long double& coefficient
, const bool isVerbose = false) {
    if(isVerbose)
        printf("using IQR threshold to calculate base:\n");
    static TypeFrameIntervalNumber lengthSub1;
    static TypeFrameInterval valueQ1, valueQ3, weightRight1, weightRight3;
    static std::function<TypeFrameInterval(const TypeFrameIntervalNumber&, const TypeFrameIntervalNumber&)> getDeviationIQRCoefficient;
    getDeviationIQRCoefficient = [&coefficient, &isVerbose](const TypeFrameIntervalNumber& indexUniqueLeft, const TypeFrameIntervalNumber& lengthUniqueRight) {
        TypeFrameIntervalNumber indexUniqueLeftSub1 = indexUniqueLeft - 1;
        lengthSub1 = sumNumUniqueDisplacementArray[lengthUniqueRight - 1] - sumNumUniqueDisplacementArray[indexUniqueLeftSub1] - 1;
        TypeFrameIntervalNumber indexQ1 = lengthSub1 >> 2, indexQ3 = (lengthSub1 * 3) >> 2;
        weightRight1 = indexQ1 & 3;
        weightRight3 = indexQ3 & 3;
        valueQ1 = (TypeFrameInterval)((
            displacementArray[sumNumUniqueDisplacementArray[indexUniqueLeftSub1] + indexQ1] * (4 - weightRight1)
            + displacementArray[sumNumUniqueDisplacementArray[indexUniqueLeftSub1] + indexQ1 + 1] * weightRight1
            ) / 4.0L + 0.5L
        );
        valueQ3 = (TypeFrameInterval)((
            displacementArray[sumNumUniqueDisplacementArray[indexUniqueLeftSub1] + indexQ3] * (4 - weightRight3)
            + displacementArray[sumNumUniqueDisplacementArray[indexUniqueLeftSub1] + indexQ3 + 1] * weightRight3
            ) / 4.0L + 0.5L
        );
        if(isVerbose)
            printf("length = %" PRIu64 ", Q1 = %" PRIu64 ", Q3 = %" PRIu64 "\n", lengthSub1 + 1, valueQ1, valueQ3);
        return (TypeFrameInterval)((valueQ3 - valueQ1) * coefficient + 0.5L);
    };
    static auto getDeviationIQR = [](const TypeFrameInterval& lastBase, const TypeFrameIntervalNumber& indexUniqueLeft, const TypeFrameIntervalNumber& lengthUniqueRight) {
        return getDeviationIQRCoefficient(indexUniqueLeft, lengthUniqueRight);
    };
    static auto checkOutlierLeft = [](const TypeFrameInterval& base, const TypeFrameInterval& valueTest, const TypeFrameInterval& deviation) {
        return valueQ1 > valueTest + deviation;
    };
    static auto checkOutlierRight = [](const TypeFrameInterval& base, const TypeFrameInterval& valueTest, const TypeFrameInterval& deviation) {
        return valueQ3 + deviation < valueTest;
    };
    return iterateBase(initialBase, getDeviationIQR, checkOutlierLeft, checkOutlierRight, isVerbose);
}

ResultBase findBaseMAD(const TypeFrameInterval& initialValueMid, const long double& coefficient
, const bool isVerbose = false) {
    if(isVerbose)
        printf("using MAD threshold to calculate base:\n");
    static std::map<TypeFrameInterval, TypeFrameIntervalNumber> absNums;
    static TypeFrameInterval valueMid, indexMid, valueABSMid;
    static std::function<TypeFrameInterval(const TypeFrameIntervalNumber&, const TypeFrameIntervalNumber&)> getDeviationMADCoefficient;
    getDeviationMADCoefficient = [&coefficient](const TypeFrameIntervalNumber& indexUniqueLeft, const TypeFrameIntervalNumber& lengthUniqueRight) {
        TypeFrameIntervalNumber indexUniqueLeftSub1 = indexUniqueLeft - 1, lengthUniqueRightSub1 = lengthUniqueRight - 1, numNow = 0;
        std::map<TypeFrameInterval, TypeFrameIntervalNumber>::const_iterator itAbsNum;
        valueMid = getMidInRange(displacementArray, sumNumUniqueDisplacementArray[indexUniqueLeftSub1], sumNumUniqueDisplacementArray[lengthUniqueRightSub1]);
        indexMid = sumNumUniqueDisplacementArray[lengthUniqueRightSub1] - sumNumUniqueDisplacementArray[indexUniqueLeftSub1];
        bool odd = indexMid & 1;
        indexMid >>= 1;
        absNums.clear();
        for(TypeFrameIntervalNumber i = indexUniqueLeft;i < lengthUniqueRight;i ++)
            // map默认初始化TypeFrameIntervalNumber为0
            absNums[valueMid > sortedUniqueDisplacementArray[i] ? valueMid - sortedUniqueDisplacementArray[i] : sortedUniqueDisplacementArray[i] - valueMid] += sumNumUniqueDisplacementArray[i] - sumNumUniqueDisplacementArray[i - 1];
        itAbsNum = absNums.begin();
        while(numNow <= indexMid && itAbsNum != absNums.end()) {
            numNow += itAbsNum->second;
            itAbsNum ++;
        }
        itAbsNum --;
        if(odd || itAbsNum->second > 1)
            return itAbsNum->first;
        valueABSMid = itAbsNum->first;
        itAbsNum --;
        valueABSMid += itAbsNum->first;
        valueABSMid = (valueABSMid >> 1) + valueABSMid & 1;
        return (TypeFrameInterval)(valueABSMid * coefficient);
    };
    static auto getDeviationMAD = [](const TypeFrameInterval& lastBase, const TypeFrameIntervalNumber& indexUniqueLeft, const TypeFrameIntervalNumber& lengthUniqueRight) {
        return getDeviationMADCoefficient(indexUniqueLeft, lengthUniqueRight);
    };
    return iterateBase(initialValueMid, getDeviationMAD, checkOutlierBaseGreaterThanDeviation, checkOutlierBaseLessThanDeviation, isVerbose);
}

ResultBase findBase(const VectorView<TypeFrameInterval>& sumDisplacementArray, const long double& coefficient
, const int opt
, const bool isVerbose) {
    if(sumDisplacementArray.size() < 3) {
        TypeFrameInterval temp = *sumDisplacementArray.rbegin() - *sumDisplacementArray.begin();
        return {
            temp,
            temp,
            temp,
            0,
            0
        };
    }
    TypeFrameInterval base = preProcess(sumDisplacementArray);
    if(isVerbose)
        fprintf(stdout, "initialBase = %" PRIu64 "\n", base);
    switch(opt) {
        case (int)TOLERATED_DEVIATION_GET_WAY::FIXED:
            return findBaseFixed(base, coefficient, isVerbose);
        case (int)TOLERATED_DEVIATION_GET_WAY::IQR_CALCULATE:
            return findBaseIQR(base, coefficient, isVerbose);
        case (int)TOLERATED_DEVIATION_GET_WAY::MAD_CALCULATE:
            return findBaseMAD(base, coefficient, isVerbose);
    }
    return {};
}

bool testPreProcess(const VectorView<TypeFrameInterval>& sumDisplacementArray) {
    preProcess(sumDisplacementArray);
    // TypeFrameInterval sum[2], lastVal = displacementArray[0];
    // TypeFrameIntervalNumber sumNum[2], numDifferent = 1, length = sumDisplacementArray.size() - 1;
    // sum[0] = 0;
    // sum[1] = lastVal;
    // sumNum[0] = 0;
    // sumNum[1] = 1;
    // for(TypeFrameIntervalNumber i = 1;i < length;i ++) {
    //     if(lastVal == displacementArray[i]) {
    //         sum[numDifferent & 1] += lastVal;
    //         sumNum[numDifferent & 1] ++;
    //         continue;
    //     }
    //     if(sumSortedDisplacementArray[numDifferent] != sum[numDifferent & 1] && sumNumUniqueDisplacementArray[numDifferent] != sumNum[numDifferent & 1]) {
    //         fprintf(stderr, "%" PRIu64 " %" PRIu64 " %" PRIu64 " %" PRIu64 "", sumSortedDisplacementArray[numDifferent], sum[numDifferent & 1], sumNumUniqueDisplacementArray[numDifferent], sumNum[numDifferent & 1]);
    //         return false;
    //     }
    //     printf("%" PRIu64 ", %" PRIu64 "\n", sum[numDifferent & 1], sumNum[numDifferent & 1]);
    //     lastVal = displacementArray[i];
    //     sum[(numDifferent + 1) & 1] = sum[numDifferent & 1] + lastVal;
    //     sumNum[(numDifferent + 1) & 1] = sumNum[numDifferent & 1] + 1;
    //     numDifferent ++;
    // }
    // printf("%" PRIu64 ", %" PRIu64 "\n*\n", sum[numDifferent & 1], sumNum[numDifferent & 1]);
    for(size_t i = 1;i < sumSortedDisplacementArray.size();i ++) {
        printf("%" PRIu64 ", %" PRIu64 "\n", sortedUniqueDisplacementArray[i], sumNumUniqueDisplacementArray[i] - sumNumUniqueDisplacementArray[i - 1]);
    }
    return true;
}