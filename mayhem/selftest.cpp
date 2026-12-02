// Known-answer functional check for mayhem/test.sh: runs Patchwork++ (fresh instance per scan
// and one instance across all scans, exercising its adaptive state) and classic Patchwork on
// the KITTI scans shipped in data/, printing ground/non-ground counts per scan. test.sh diffs
// these lines against mayhem/selftest_expected.txt.
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <Eigen/Dense>

#include "patchwork/patchwork.h"
#include "patchwork/patchworkpp.h"

static bool read_bin(const std::string &path, Eigen::MatrixXf &cloud) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return false;
  std::vector<char> buf((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  size_t rows = buf.size() / 16;
  cloud.resize(rows, 4);
  const float *f = reinterpret_cast<const float *>(buf.data());
  for (size_t i = 0; i < rows; i++)
    for (int j = 0; j < 4; j++) cloud(i, j) = f[4 * i + j];
  return true;
}

int main(int argc, char **argv) {
  std::streambuf *out = std::cout.rdbuf();
  patchwork::Params params;
  params.verbose = false;
  patchwork::PatchWorkpp seq(params);
  for (int a = 1; a < argc; a++) {
    Eigen::MatrixXf cloud;
    if (!read_bin(argv[a], cloud)) {
      std::fprintf(stderr, "cannot read %s\n", argv[a]);
      return 2;
    }
    std::string name = argv[a];
    name = name.substr(name.find_last_of('/') + 1);

    patchwork::PatchWorkpp pp(params);
    pp.estimateGround(cloud);
    std::printf("pp %s points=%ld ground=%ld nonground=%ld centers=%ld\n", name.c_str(),
                (long)cloud.rows(), (long)pp.getGroundIndices().size(),
                (long)pp.getNongroundIndices().size(), (long)pp.getCenters().rows());

    seq.estimateGround(cloud);
    std::printf("ppseq %s ground=%ld nonground=%ld\n", name.c_str(),
                (long)seq.getGroundIndices().size(), (long)seq.getNongroundIndices().size());

    patchwork::PatchWork pw{patchwork::PatchworkParams()};
    pw.estimateGround(cloud);
    std::printf("pw %s ground=%ld nonground=%ld height=%.3f\n", name.c_str(),
                (long)pw.getGroundIndices().size(), (long)pw.getNongroundIndices().size(),
                pw.getHeight());
  }
  std::cout.rdbuf(out);
  return 0;
}
