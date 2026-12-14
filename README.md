# INTT time carry-over fix

Repair of the raw INTT hits in the sPHENIX streaming DSTs (DST_STREAMING_EVENT_intt0..7).
It runs before the INTT hit unpacking.

Two problems are seen in the raw hit words:

1. On some half-ladders the timing part of a hit word (ADC, amplitude, FPHX_BCO) is one word
   later or one word earlier than its chip/channel part. Step 1 finds this from the data and puts
   the timing part back. This is the same change as coresoftware PR 4597, without a file of bad periods.
2. Words that a chip has not sent before the end of a strobe are written after the next strobe
   header, so they are decoded 120 crossings late. Step 2 moves them back to their strobe.

## Files

- `src/InttStrobeRepair.h`: step 1 and step 2 on the raw hit words of one half-ladder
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
- Tested on O+O 2025 streaming DSTs.
