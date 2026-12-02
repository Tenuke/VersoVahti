#pragma once

// Pure calculation for one zone: calibrated moisture percentages, no I/O.
// These modes are separate from legacy global moisture-mode IDs.
enum class ZoneMoistureMode {
  Average,
  Driest,
  Wettest,
  WeightedAverage
};

// Returns 0..100, or -1 for invalid input. Never treats a failed reading as dry.
// Caller supplies exactly the configured sensor count (1 or 2). Reducing two
// sensors to one after a fault requires an explicit policy outside this helper.
// Weight belongs to values[0]; values[1] gets 100 - firstWeightPercent.
// Integer division truncates as in the existing global moisture calculations.
inline int calculateZoneMoisture(const int* values, int count,
                                 ZoneMoistureMode mode, int firstWeightPercent = 50) {
  if (values == nullptr || count < 1 || count > 2) return -1;
  if (mode != ZoneMoistureMode::Average && mode != ZoneMoistureMode::Driest &&
      mode != ZoneMoistureMode::Wettest && mode != ZoneMoistureMode::WeightedAverage)
    return -1;
  if (mode == ZoneMoistureMode::WeightedAverage &&
      (firstWeightPercent < 0 || firstWeightPercent > 100)) return -1;
  for (int i = 0; i < count; ++i) {
    if (values[i] < 0 || values[i] > 100) return -1;
  }
  if (count == 1) return values[0];
  if (mode == ZoneMoistureMode::Driest)
    return values[0] < values[1] ? values[0] : values[1];
  if (mode == ZoneMoistureMode::Wettest)
    return values[0] > values[1] ? values[0] : values[1];
  if (mode == ZoneMoistureMode::WeightedAverage)
    return (values[0] * firstWeightPercent + values[1] * (100 - firstWeightPercent)) / 100;
  return (values[0] + values[1]) / 2;
}
