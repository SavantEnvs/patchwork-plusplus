// Patchwork++ ground segmentation (patchwork::PatchWorkpp::estimateGround) with default Params,
// fed a fuzzed point cloud (KITTI .bin layout: float32 x,y,z,intensity per point).
// A fresh PatchWorkpp per input: estimateGround keeps adaptive per-frame state.
#include <cstddef>
#include <cstdint>

#include "cloud_from_bytes.h"
#include "patchwork/patchworkpp.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  SilenceCout();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  Eigen::MatrixXf cloud = CloudFromBytes(data, size);
  patchwork::Params params;
  params.verbose = false;
  patchwork::PatchWorkpp pp(params);
  pp.estimateGround(cloud);
  Eigen::MatrixX3f ground    = pp.getGround();
  Eigen::MatrixX3f nonground = pp.getNonground();
  Eigen::VectorXi gi         = pp.getGroundIndices();
  Eigen::VectorXi ni         = pp.getNongroundIndices();
  Eigen::MatrixX3f centers   = pp.getCenters();
  Eigen::MatrixX3f normals   = pp.getNormals();
  (void)ground; (void)nonground; (void)gi; (void)ni; (void)centers; (void)normals;
  return 0;
}
