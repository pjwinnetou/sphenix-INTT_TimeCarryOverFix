#!/bin/bash
# run_one.sh <segment> <queue 0|1> [nevents] [outdir]: INTT repair without/with the queue, then hits and clusters per half-ladder, on one DST_COMBINED file of run 79516
seg=$(printf "%05d" $1)
q=$2
nev=${3:-0}
P=/sphenix/user/jpark4/Analysis/InttRepair/pp79516_queue
out=${4:-$P/out/scan}
source /opt/sphenix/core/bin/sphenix_setup.sh -n ana.591
export LD_LIBRARY_PATH=$P/install/lib:$LD_LIBRARY_PATH
export ROOT_INCLUDE_PATH=$P/install/include:$OFFLINE_MAIN/rootmacros:$ROOT_INCLUDE_PATH
in=/sphenix/lustre01/sphnxpro/production/run3pp/physics/ana581_2026p005_v001/DST_COMBINED/run_00079500_00079600/DST_COMBINED_run3pp_ana581_2026p005_v001-00079516-$seg.root
mkdir -p $out
cd $out
if [ "$q" = "1" ]; then b=true; else b=false; fi
root.exe -l -b -q "$P/macro/Fun4All_Queue.C(\"$in\",\"count_q${q}_$seg.root\",$nev,$b)" > log_q${q}_$seg.txt 2>&1
