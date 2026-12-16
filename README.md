# INTT time carry-over fix

Repair of the raw INTT hits in the sPHENIX streaming DSTs (DST_STREAMING_EVENT_intt0..7).
It runs before the INTT hit unpacking.

Three problems are seen in the raw hit words:

1. On some half-ladders the timing part of a hit word (lower 16 bits: FPHX_BCO, flags, amplitude)
   is one word later or one word earlier than its chip/channel part (upper 16 bits: ADC, chip,
   channel). Step 1 finds this from the data and puts the timing part back. This is the same change
   as coresoftware PR 4597, without a file of bad periods. PR 4597 moves the ADC with the timing
   part. Here the ADC stays with chip and channel, as in the two 16-bit words per hit of the first
   INTT decoder (online_distribution, 2022).
2. Words that a chip has not sent before the end of a strobe are written after the next strobe
   header, so they are decoded 120 crossings late. Step 2 moves them back to their strobe.
3. On a few half-ladders one FPHX_BCO value has a hit word in most strobes (repeated FPHX_BCO),
   for example FPHX_BCO 0 in about 25% of all hit words of the half-ladder. It comes and goes in
   time. Step 3 finds it from the data and removes the hit words at that FPHX_BCO. If, without them,
   less than 0.98 of the pairs of the half-ladder have the same FPHX_BCO, it removes all hit words of
   the half-ladder while the repeated FPHX_BCO is there.

## Files

- `src/InttStrobeRepair.h`: steps 1, 2 and 3 on the raw hit words of one half-ladder
- `src/InttRepairReco.h`, `src/InttRepairReco.cc`: Fun4All module that applies them to INTTRAWHIT_0..7
- `macro/Fun4All_InttRepair.C`: example: repair, INTT hit unpacking and clustering, DST output

## Build

```
source /opt/sphenix/core/bin/sphenix_setup.sh -n new
mkdir build && cd build
../src/autogen.sh --prefix=$MYINSTALL
make install
export LD_LIBRARY_PATH=$MYINSTALL/lib:$LD_LIBRARY_PATH
export ROOT_INCLUDE_PATH=$MYINSTALL/include:$ROOT_INCLUDE_PATH
```

## Run

`intt.list` has the 8 DST_STREAMING_EVENT_intt files of one segment, one per line.

```
root -l -b -q 'macro/Fun4All_InttRepair.C("intt.list", "DST_INTT_REPAIRED.root", 1000)'
```

## Notes

- The first 50 events of a job are read twice. The first time they only find the state of each
  half-ladder, and nothing is written. Then the inputs go back to the first event
  (Fun4AllSyncManager::PushBackInputMgrsEvents) and the job runs from there with the repair.
  No event is dropped. A job needs at least 50 events.
- Step 2 uses fixed FPHX_BCO values. They are made for runs where the hits of the triggered
  collision have strobe BCO + FPHX_BCO - GL1 BCO = 24 (p+p and O+O 2025).
- Step 3: a repeated FPHX_BCO has a hit word in more than 30% of the strobes of the half-ladder,
  over about the last 1000 strobes. Run 82420: repeated FPHX_BCO in 59-100% of the strobes, any FPHX_BCO
  of the other half-ladders in at most 22% (a noisy one), most of them 2-3%. All hits of one
  collision are in one strobe, so a large collision counts only once. The hit words with the repeated
  FPHX_BCO are removed. If less than 0.98 of the pairs of the other hit words (two consecutive hit
  words of one strobe on neighbouring channels of one chip) have the same FPHX_BCO, over about the last
  1000 pairs, all hit words of the half-ladder are removed. This is also done until 100 pairs are counted.
- Tested on O+O 2025 streaming DSTs and DST_COMBINED.
