#include "InttNextEvent.h"

#include <ffarawobjects/Gl1Packet.h>
#include <ffarawobjects/InttRawHit.h>
#include <ffarawobjects/InttRawHitContainer.h>

#include <fun4all/Fun4AllReturnCodes.h>

#include <phool/getClass.h>

#include <algorithm>
#include <iostream>

namespace
{
  const uint64_t MASK40 = (1ULL << 40U) - 1;
  const int NSERVER = 8;
  const int NFEE = 14;
}  // namespace

InttNextEvent::InttNextEvent(const std::string &name)
  : SubsysReco(name)
{
}

int InttNextEvent::process_event(PHCompositeNode *topNode)
{
  if (!m_record)
  {
    return Fun4AllReturnCodes::EVENT_OK;
  }

  Event e;
  auto *gl1 = findNode::getClass<Gl1Packet>(topNode, "GL1RAWHIT");
  e.gl1 = gl1 ? (((uint64_t) gl1->lValue(0, "BCO")) & MASK40) : 0;
  e.hl.resize(NHL);
  std::vector<std::map<uint64_t, Word>> first(NHL);
  for (int s = 0; s < NSERVER; s++)
  {
    auto *cont = findNode::getClass<InttRawHitContainer>(topNode, "INTTRAWHIT_" + std::to_string(s));
    if (!cont)
    {
      continue;
    }
    for (unsigned int i = 0; i < cont->get_nhits(); i++)
    {
      InttRawHit *h = cont->get_hit(i);
      if (h->get_fee() >= NFEE)
      {
        continue;
      }
      const uint64_t bco = h->get_bco();
      e.first = e.any ? std::min(e.first, bco) : bco;
      e.last = e.any ? std::max(e.last, bco) : bco;
      e.any = true;
      auto &m = first[s * NFEE + h->get_fee()];
      if (m.count(bco))
      {
        continue;
      }
      Word &w = m[bco];
      w.bco = bco;
      w.packetid = h->get_packetid();
      w.word = h->get_word();
      w.fee = h->get_fee();
      w.channel_id = h->get_channel_id();
      w.chip_id = h->get_chip_id();
      w.adc = h->get_adc();
      w.fphx = h->get_FPHX_BCO();
      w.full_fphx = h->get_full_FPHX();
      w.full_roc = h->get_full_ROC();
      w.amplitude = h->get_amplitude();
      w.event_counter = h->get_event_counter();
    }
  }
  for (int hl = 0; hl < NHL; hl++)
  {
    for (const auto &[bco, w] : first[hl])
    {
      e.hl[hl].push_back(w);
    }
  }
  if (Verbosity() > 0)
  {
    const long long prev = m_ev.empty() ? 0 : (long long) (e.gl1 - m_ev.back().gl1);
    std::cout << Name() << ": event " << m_ev.size() << " GL1 BCO " << e.gl1 << " (+" << prev << ")"
              << ", strobe BCO - GL1 BCO from " << (long long) (e.first - e.gl1) << " to " << (long long) (e.last - e.gl1) << std::endl;
  }
  m_index.emplace(e.gl1, m_ev.size());
  m_ev.push_back(std::move(e));
  // first read: nothing after this module runs
  return Fun4AllReturnCodes::ABORTEVENT;
}

InttNextEvent::Result InttNextEvent::NextWord(uint64_t gl1, int hl, uint64_t s_last, Word &out) const
{
  const auto it = m_index.find(gl1);
  if (it == m_index.end() || it->second + 1 >= m_ev.size())
  {
    return NO_NEXT;
  }
  const Event &a = m_ev[it->second];
  const Event &b = m_ev[it->second + 1];
  // the strobe after the last strobe of this event must be in the next event
  if (!a.any || !b.any || b.first > a.last + 120)
  {
    return GAP;
  }
  // the strobes of the half-ladder up to the last strobe of this event are all in this event
  for (const Word &w : b.hl[hl])
  {
    if (w.bco > s_last)
    {
      out = w;
      return FOUND;
    }
  }
  return NOT_IN_NEXT;
}
