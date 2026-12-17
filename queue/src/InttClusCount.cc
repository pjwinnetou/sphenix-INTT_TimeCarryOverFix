#include "InttClusCount.h"

#include "InttRepairReco.h"

#include <ffarawobjects/Gl1Packet.h>

#include <intt/InttMapping.h>

#include <trackbase/InttDefs.h>
#include <trackbase/TrkrCluster.h>
#include <trackbase/TrkrClusterContainer.h>
#include <trackbase/TrkrDefs.h>
#include <trackbase/TrkrHitSet.h>
#include <trackbase/TrkrHitSetContainer.h>

#include <fun4all/Fun4AllReturnCodes.h>

#include <phool/getClass.h>

#include <TFile.h>
#include <TTree.h>

#include <iostream>

namespace
{
  const uint64_t MASK40 = (1ULL << 40U) - 1;
  int key(int layer, int phi, int z) { return layer * 1000 + phi * 10 + z; }
}  // namespace

InttClusCount::InttClusCount(const std::string &name, const std::string &outfile, InttRepairReco *repair)
  : SubsysReco(name)
  , m_outfile(outfile)
  , m_repair(repair)
{
}

int InttClusCount::InitRun(PHCompositeNode * /*topNode*/)
{
  m_hl.clear();
  for (int s = 0; s < 8; s++)
  {
    for (int fee = 0; fee < 14; fee++)
    {
      for (int chip = 0; chip < 26; chip++)
      {
        InttNameSpace::RawData_s raw;
        raw.felix_server = s;
        raw.felix_channel = fee;
        raw.chip = chip;
        raw.channel = 0;
        const InttNameSpace::Offline_s ofl = InttNameSpace::ToOffline(raw);
        m_hl[key(ofl.layer, ofl.ladder_phi, ofl.ladder_z)] = s * 14 + fee;
      }
    }
  }
  std::cout << Name() << ": " << m_hl.size() << " sensors mapped to half-ladders" << std::endl;
  return Fun4AllReturnCodes::EVENT_OK;
}

int InttClusCount::process_event(PHCompositeNode *topNode)
{
  auto *gl1 = findNode::getClass<Gl1Packet>(topNode, "GL1RAWHIT");
  const uint64_t g = gl1 ? (((uint64_t) gl1->lValue(0, "BCO")) & MASK40) : 0;
  if (m_nev == 0)
  {
    m_gl1first = g;
  }
  m_gl1last = g;
  m_nev++;

  auto *hsc = findNode::getClass<TrkrHitSetContainer>(topNode, "TRKR_HITSET");
  if (hsc)
  {
    const auto range = hsc->getHitSets(TrkrDefs::TrkrId::inttId);
    for (auto it = range.first; it != range.second; ++it)
    {
      const TrkrDefs::hitsetkey hsk = it->first;
      const auto f = m_hl.find(key(TrkrDefs::getLayer(hsk), InttDefs::getLadderPhiId(hsk), InttDefs::getLadderZId(hsk)));
      if (f == m_hl.end())
      {
        continue;
      }
      const long n = it->second->size();
      m_nhit[0][f->second] += n;
      if (InttDefs::getTimeBucketId(hsk) == 0)
      {
        m_nhit[1][f->second] += n;
      }
    }
  }

  auto *cc = findNode::getClass<TrkrClusterContainer>(topNode, "TRKR_CLUSTER");
  if (cc)
  {
    for (const TrkrDefs::hitsetkey hsk : cc->getHitSetKeys(TrkrDefs::TrkrId::inttId))
    {
      const auto f = m_hl.find(key(TrkrDefs::getLayer(hsk), InttDefs::getLadderPhiId(hsk), InttDefs::getLadderZId(hsk)));
      if (f == m_hl.end())
      {
        continue;
      }
      const bool tb0 = (InttDefs::getTimeBucketId(hsk) == 0);
      const auto range = cc->getClusters(hsk);
      for (auto it = range.first; it != range.second; ++it)
      {
        const long size = (long) (it->second->getPhiSize() + 0.5);
        m_nclus[0][f->second]++;
        m_size[0][f->second] += size;
        if (tb0)
        {
          m_nclus[1][f->second]++;
          m_size[1][f->second] += size;
        }
      }
    }
  }

  if (m_repair)
  {
    for (int hl = 0; hl < NHL; hl++)
    {
      const int st = m_repair->State(hl);
      m_nstate[st == 9 ? 3 : st + 1][hl]++;
    }
  }
  return Fun4AllReturnCodes::EVENT_OK;
}

int InttClusCount::End(PHCompositeNode * /*topNode*/)
{
  std::array<Long64_t, NHL> edge{};
  std::array<Long64_t, NHL> added{};
  std::array<std::array<Long64_t, NHL>, 4> queue{};
  if (m_repair)
  {
    for (int hl = 0; hl < NHL; hl++)
    {
      edge[hl] = m_repair->Edge(hl);
      added[hl] = m_repair->Added(hl);
      for (int r = 0; r < 4; r++)
      {
        queue[r][hl] = m_repair->Queue(hl, r);
      }
    }
  }
  TFile *f = TFile::Open(m_outfile.c_str(), "RECREATE");
  TTree *t = new TTree("f", "one entry per file");
  t->Branch("nev", &m_nev, "nev/L");
  t->Branch("gl1first", &m_gl1first, "gl1first/l");
  t->Branch("gl1last", &m_gl1last, "gl1last/l");
  t->Branch("nhit", m_nhit.data(), "nhit[2][112]/L");
  t->Branch("nclus", m_nclus.data(), "nclus[2][112]/L");
  t->Branch("size", m_size.data(), "size[2][112]/L");
  t->Branch("nstate", m_nstate.data(), "nstate[4][112]/L");
  t->Branch("edge", edge.data(), "edge[112]/L");
  t->Branch("added", added.data(), "added[112]/L");
  t->Branch("queue", queue.data(), "queue[4][112]/L");
  t->Fill();
  t->Write();
  f->Close();
  std::cout << Name() << ": " << m_nev << " events, wrote " << m_outfile << std::endl;
  return Fun4AllReturnCodes::EVENT_OK;
}
