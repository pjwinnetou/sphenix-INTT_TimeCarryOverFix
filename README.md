# INTT time carry-over fix

Repair of the raw INTT hits in the sPHENIX streaming DSTs (DST_STREAMING_EVENT_intt0..7).
It runs before the INTT hit unpacking.

Three problems are seen in the raw hit words:

1. On some half-ladders the timing part of a hit word (ADC, amplitude, FPHX_BCO) is one word
   later or one word earlier than its chip/channel part. Step 1 finds this from the data and puts
   the timing part back. This is the same change as coresoftware PR 4597, without a file of bad periods.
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

## Queue test on DST_COMBINED (`queue/`)

In DST_COMBINED each event has only the strobes inside its trigger window. On a half-ladder in
state -1 or +1, step 1 makes each hit from two consecutive words. The last hit of the half-ladder in
the event needs the next word, which comes after the window, so step 1 drops it. The queue takes this
next word from the next event, if the next event starts right after this one.

- `queue/src`: the module with the queue (`InttRepairReco::SetNext`), `InttNextEvent` (first read of
  the file: keeps, per event, the first word of each strobe of each half-ladder) and `InttClusCount`
  (hits, clusters and cluster phi size per half-ladder, TB = any and TB = 0). Library
  `libInttRepairQueue`. `InttStrobeRepair.h` is the same as in `src/`.
- `queue/macro/Fun4All_Queue.C`: repair without or with the queue, official INTT hit unpacking and
  clustering, `InttClusCount`. With the queue the file is read twice.
- `queue/macro/run_one.sh`, `queue.job`, `jobs.list`: condor, one DST_COMBINED file of run 79516 per
  job (every 50th file), without (0) and with (1) the queue.
- `queue/macro/draw_queue.C`: one half-ladder in the layout of the InttWordShift comparison pages.
- `queue/macro/draw_queue_proof.C`: hits with the queue / without the queue per file, and hits per
  event of the shifted files / files with no shifted event.
- The paths in these macros point to `/sphenix/user/jpark4/Analysis/InttRepair/pp79516_queue`.

Result for run 79516, L3 phi=0 s/n=0, 757 files, 72 of them shifted in all events (72000 events):

- The queue finds the next word in 20943 events (29%). In 45188 events (63%) the next event starts
  after a gap, so the word is in no event. In 4950 events (7%) the next event has no later word of
  the half-ladder.
- In files with no shifted event the queue adds no hit. In the shifted files it adds 2.8% hits.
- Hits per event of the shifted files / files with no shifted event: 0.915 without the queue,
  0.940 with the queue.
