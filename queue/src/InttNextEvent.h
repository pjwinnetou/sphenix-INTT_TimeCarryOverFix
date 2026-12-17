// InttNextEvent: the next event for the queue test of InttRepairReco.
//
// In state -1 or +1 the hit with the last timing part of a half-ladder in the event needs one more
// word: the next word of that half-ladder after the event. It is in the next event if the windows
// of the two events leave no strobe out.
//
// For this test the file is read twice. In the first read (SetRecord(true)) this module keeps, for
// every event, the first word of each strobe of each half-ladder and the first and last strobe BCO
// of the event, and stops the event. In the second read InttRepairReco asks it for the next word.
// In production the same would be a queue of events in the input stage.
#ifndef INTTREPAIRQUEUE_INTTNEXTEVENT_H
#define INTTREPAIRQUEUE_INTTNEXTEVENT_H

#include <fun4all/SubsysReco.h>

#include <cstdint>
#include <map>
#include <string>
#include <vector>

class PHCompositeNode;

class InttNextEvent : public SubsysReco
{
 public:
  static const int NHL = 112;

  // copy of one InttRawHit
  struct Word
  {
    uint64_t bco{0};
    int32_t packetid{0};
    uint32_t word{0};
    uint16_t fee{0};
    uint16_t channel_id{0};
    uint16_t chip_id{0};
    uint16_t adc{0};
    uint16_t fphx{0};
    uint16_t full_fphx{0};
    uint16_t full_roc{0};
    uint16_t amplitude{0};
    uint32_t event_counter{0};
  };

  enum Result
  {
    FOUND = 0,
    NO_NEXT = 1,     // no next event in the first read
    GAP = 2,         // strobes between the two events are in no event
    NOT_IN_NEXT = 3  // the half-ladder has no later word in the next event
  };

  InttNextEvent(const std::string &name = "InttNextEvent");
  ~InttNextEvent() override = default;

  int process_event(PHCompositeNode *topNode) override;

  void SetRecord(const bool b) { m_record = b; }
  int NRecorded() const { return m_ev.size(); }

  // next word of half-ladder hl after its last strobe s_last in the event with GL1 BCO gl1
  Result NextWord(uint64_t gl1, int hl, uint64_t s_last, Word &out) const;

 private:
  struct Event
  {
    uint64_t gl1{0};
    uint64_t first{0};  // first strobe BCO of the event (all servers)
    uint64_t last{0};   // last strobe BCO of the event (all servers)
    bool any{false};
    std::vector<std::vector<Word>> hl;  // per half-ladder: first word of each strobe, strobes in rising order
  };

  bool m_record{false};
  std::vector<Event> m_ev;
  std::map<uint64_t, size_t> m_index;  // GL1 BCO -> event
};

#endif
