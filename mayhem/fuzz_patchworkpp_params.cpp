// Patchwork++ with fuzzed scalar Params (feature flags, thresholds, ranges, iteration counts)
// and 1-3 consecutive frames on ONE PatchWorkpp instance, so the cross-frame adaptive state
// (elevation/flatness storage, update_*_thr, temporal ground revert) is exercised.
// Scalars stay within documented-meaningful ranges (min_range < max_range, positive counts);
// the zone/ring/sector vectors stay at their defaults (developer configuration, not input).
// Parameters are read from the END of the input, the clouds from the front.
#include <cstddef>
#include <cstdint>
#include <vector>

#include <fuzzer/FuzzedDataProvider.h>

#include "cloud_from_bytes.h"
#include "patchwork/patchworkpp.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  SilenceCout();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  FuzzedDataProvider fdp(data, size);
  patchwork::Params p;
  p.verbose     = false;
  p.enable_RNR  = !fdp.ConsumeBool();
  p.enable_RVPF = !fdp.ConsumeBool();
  p.enable_TGR  = !fdp.ConsumeBool();
  p.num_iter    = fdp.ConsumeIntegralInRange<int>(1, 5);
  p.num_lpr     = fdp.ConsumeIntegralInRange<int>(1, 50);
  p.num_min_pts = fdp.ConsumeIntegralInRange<int>(3, 50);
  p.RNR_ver_angle_thr = fdp.ConsumeFloatingPointInRange<double>(-45.0, 0.0);
  p.RNR_intensity_thr = fdp.ConsumeFloatingPointInRange<double>(0.0, 1.0);
  p.sensor_height     = fdp.ConsumeFloatingPointInRange<double>(0.3, 3.0);
  p.th_seeds          = fdp.ConsumeFloatingPointInRange<double>(0.01, 1.0);
  p.th_dist           = fdp.ConsumeFloatingPointInRange<double>(0.01, 1.0);
  p.th_seeds_v        = fdp.ConsumeFloatingPointInRange<double>(0.01, 1.0);
  p.th_dist_v         = fdp.ConsumeFloatingPointInRange<double>(0.01, 1.0);
  p.min_range         = fdp.ConsumeFloatingPointInRange<double>(0.5, 10.0);
  p.max_range         = p.min_range + fdp.ConsumeFloatingPointInRange<double>(5.0, 200.0);
  p.uprightness_thr   = fdp.ConsumeFloatingPointInRange<double>(0.1, 0.99);
  p.adaptive_seed_selection_margin = fdp.ConsumeFloatingPointInRange<double>(-3.0, 0.0);
  p.max_flatness_storage  = fdp.ConsumeIntegralInRange<int>(1, 1000);
  p.max_elevation_storage = fdp.ConsumeIntegralInRange<int>(1, 1000);
  const int frames = fdp.ConsumeIntegralInRange<int>(1, 3);

  std::vector<uint8_t> rest = fdp.ConsumeRemainingBytes<uint8_t>();
  patchwork::PatchWorkpp pp(p);
  const size_t chunk = rest.size() / frames;
  for (int f = 0; f < frames; f++) {
    Eigen::MatrixXf cloud = CloudFromBytes(rest.data() + f * chunk, chunk);
    pp.estimateGround(cloud);
    Eigen::MatrixX3f ground = pp.getGround();
    Eigen::VectorXi gi      = pp.getGroundIndices();
    Eigen::MatrixX3f normals = pp.getNormals();
    (void)ground; (void)gi; (void)normals;
  }
  return 0;
}
