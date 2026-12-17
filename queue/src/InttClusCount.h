// InttClusCount: per half-ladder, after the official INTT hit unpacking and clustering, counts over
// the file the INTT hits (TRKR_HITSET), the clusters (TRKR_CLUSTER) and the sum of the cluster phi
// sizes, for all time buckets and for time bucket 0. Writes one tree entry per file, with the number
// of events, the first and last GL1 BCO, the repair state per event and the queue counters.
#ifndef INTTREPAIRQUEUE_INTTCLUSCOUNT_H
#define INTTREPAIRQUEUE_INTTCLUSCOUNT_H

#include <fun4all/SubsysReco.h>

#include <Rtypes.h>

#include <array>
#include <cstdint>
#include <map>
#include <string>

class InttRepairReco;
class PHCompositeNode;
class TFile;
class TTree;

class InttClusCount : public SubsysReco
{
 public:
  static const int NHL = 112;

  InttClusCount(const std::string &name, const std::string &outfile, InttRepairReco *repair);
  ~InttClusCount() override = default;

  int InitRun(PHCompositeNode *topNode) override;
  int process_event(PHCompositeNode *topNode) override;
  int End(PHCompositeNode *topNode) override;

 private:
  std::string m_outfile;
  InttRepairReco *m_repair{nullptr};
  std::map<int, int> m_hl;  // layer * 1000 + ladder_phi * 10 + ladder_z -> half-ladder

  Long64_t m_nev{0};
  ULong64_t m_gl1first{0};
  ULong64_t m_gl1last{0};
  // [0]: all time buckets, [1]: time bucket 0
  std::array<std::array<Long64_t, NHL>, 2> m_nhit{};
  std::array<std::array<Long64_t, NHL>, 2> m_nclus{};
  std::array<std::array<Long64_t, NHL>, 2> m_size{};
  std::array<std::array<Long64_t, NHL>, 4> m_nstate{};  // events in state -1, 0, +1, not known
};

#endif
