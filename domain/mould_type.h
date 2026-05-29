#pragma once

#include "keyi_config.h"

#include <cstdint>
enum class MouldType:int {
  kSecond = 0,
  kMinute = 1,
  kHour = 2,
  kDay = 3,
  kWeek = 4,
  kMonth = 5,
  kYear = 6,
  kCount = 7
};

inline uint32_t MouldTypeToAmount(uint32_t amount,MouldType type) {
  switch (type) {
    case MouldType::kSecond:
      return amount;
    case MouldType::kMinute:
      return kOneMinuteSeconds * amount;
    case MouldType::kHour:
      return kOneHourSeconds * amount;
    case MouldType::kDay:
      return kOneDaySeconds * amount;
    case MouldType::kWeek:
      return kOneWeekSeconds * amount;
    case MouldType::kMonth:
      return kOneMonthSeconds * amount;
    case MouldType::kYear:
      return kOneYearSeconds * amount;
    case MouldType::kCount:
      return amount;
  }
  return amount;
}