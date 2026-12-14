// InttRepairReco: repairs the raw INTT hits of the streaming DSTs (INTTRAWHIT_0..7) before the INTT hit unpacking.
//   step 1: puts the timing part of each hit word back to its chip/channel part
//   step 2: moves hits written after the next strobe header back to their strobe
// The rules are in InttStrobeRepair.h. The state of each half-ladder is followed event by event.
// The first events of a job (SetWarmup) are used only to find the states and are dropped.
#ifndef INTTREPAIR_INTTREPAIRRECO_H
#define INTTREPAIR_INTTREPAIRRECO_H

#include "InttStrobeRepair.h"

#include <fun4all/SubsysReco.h>

#include <array>
#include <string>

class PHCompositeNode;

class InttRepairReco : public SubsysReco
{
 public:
  static const int NHL = 112;  // half-ladders: 8 servers x 14 FELIX channels

  InttRepairReco(const std::string &name = "InttRepairReco");
  ~InttRepairReco() override = default;

  int process_event(PHCompositeNode *topNode) override;
  int End(PHCompositeNode *topNode) override;

  void SetDoStep1(const bool b) { m_do_step1 = b; }
  void SetDoStep2(const bool b) { m_do_step2 = b; }
  void SetWarmup(const int n) { m_warmup = n; }

 private:
  bool m_do_step1{true};
  bool m_do_step2{true};
  int m_warmup{300};
  long m_nevent{0};

  std::array<inttrepair::StateTracker, NHL> m_tracker;
  std::array<inttrepair::HotFinder, NHL> m_hot;
  std::array<inttrepair::RepeatFinder, NHL> m_repeat;
  std::array<int, NHL> m_state{};  // state at the last event, 9 = not known yet

  // counters after the warm-up, for the summary at the end
  long m_nhit{0};
  long m_nunknown{0};  // hits of half-ladders whose state is not known yet
  long m_nretimed{0};  // step 1: FPHX_BCO or strobe changed
  long m_nedge{0};     // step 1: dropped, the timing part is outside the event
  long m_nlost{0};     // step 1: dropped, repeated old chip/channel part
  long m_nmoved{0};    // step 2: moved to the strobe before
  long m_nrestored{0};  // step 2: of these, FPHX_BCO restored
  std::array<long, 5> m_nrule{};  // step 2: moved hits by rule 1..4
};

#endif
