// Classic Patchwork ground segmentation (patchwork::PatchWork::estimateGround, default
// PatchworkParams, ATAT on) fed a fuzzed point cloud (KITTI .bin layout: float32 x,y,z,intensity).
#include <cstddef>
#include <cstdint>
#include <vector>

#include "cloud_from_bytes.h"
#include "patchwork/patchwork.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  SilenceCout();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  Eigen::MatrixXf cloud = CloudFromBytes(data, size);
  patchwork::PatchWork pw{patchwork::PatchworkParams()};
  pw.estimateGround(cloud);
  Eigen::MatrixX3f ground    = pw.getGround();
  Eigen::MatrixX3f nonground = pw.getNonground();
  std::vector<int> gi        = pw.getGroundIndices();
  std::vector<int> ni        = pw.getNongroundIndices();
  (void)ground; (void)nonground; (void)gi; (void)ni; (void)pw.getHeight();
  return 0;
}
