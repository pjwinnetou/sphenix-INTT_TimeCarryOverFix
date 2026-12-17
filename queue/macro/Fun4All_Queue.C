// INTT repair (steps 1+2+3) on one DST_COMBINED file, then the official INTT hit unpacking and
// clustering, then hits, clusters and cluster phi size per half-ladder (InttClusCount).
// queue = false: the repair as it is.
// queue = true:  the repair with the queue. The file is read twice: the first read keeps the next
//                event (InttNextEvent), the second read does the repair.
// Both: learning pass of 50 events as in the repo macro, the events are read again from the start.
// usage: root -l -b -q 'Fun4All_Queue.C("DST_COMBINED_....root", "count.root", 0, true)'
#include <GlobalVariables.C>

#include <Trkr_Clustering.C>

#include <inttrepairqueue/InttClusCount.h>
#include <inttrepairqueue/InttNextEvent.h>
#include <inttrepairqueue/InttRepairReco.h>

#include <ffamodules/CDBInterface.h>
#include <ffamodules/FlagHandler.h>

#include <fun4all/Fun4AllDstInputManager.h>
#include <fun4all/Fun4AllRunNodeInputManager.h>
#include <fun4all/Fun4AllServer.h>
#include <fun4all/Fun4AllUtils.h>

#include <phool/recoConsts.h>

#include <TFile.h>
#include <TTree.h>

#include <algorithm>
#include <string>

R__LOAD_LIBRARY(libfun4all.so)
R__LOAD_LIBRARY(libffamodules.so)
R__LOAD_LIBRARY(libintt.so)
R__LOAD_LIBRARY(libInttRepairQueue.so)

void Fun4All_Queue(const std::string &infile, const std::string &outfile = "count.root", const int nevents = 0, const bool queue = true, const bool step3 = true)
{
  // events in the file
  TFile *fin = TFile::Open(infile.c_str());
  const int nfile = ((TTree *) fin->Get("T"))->GetEntries();
  fin->Close();
  const int nrep = (nevents > 0 && nevents < nfile) ? nevents : nfile;

  auto *se = Fun4AllServer::instance();
  se->Verbosity(0);
  auto *rc = recoConsts::instance();
  const std::pair<int, int> runseg = Fun4AllUtils::GetRunSegment(infile);
  rc->set_IntFlag("RUNNUMBER", runseg.first);
  rc->set_uint64Flag("TIMESTAMP", runseg.first);
  Enable::CDB = true;
  rc->set_StringFlag("CDB_GLOBALTAG", "newcdbtag");

  auto *in = new Fun4AllDstInputManager("DSTin");
  in->fileopen(infile);
  se->registerInputManager(in);

  auto *ingeo = new Fun4AllRunNodeInputManager("GeoIn");
  ingeo->AddFile(CDBInterface::instance()->getUrl("Tracking_Geometry"));
  se->registerInputManager(ingeo);

  se->registerSubsystem(new FlagHandler());

  auto *next = new InttNextEvent();
  se->registerSubsystem(next);
  auto *repair = new InttRepairReco();
  repair->SetDoStep3(step3);
  if (queue)
  {
    repair->SetNext(next);
  }
  se->registerSubsystem(repair);

  for (int server = 0; server < 8; server++)
  {
    Intt_HitUnpacking(std::to_string(server));
  }
  Intt_Clustering();

  se->registerSubsystem(new InttClusCount("InttClusCount", outfile, repair));

  if (queue)
  {
    // first read: keep the next event of every repaired event
    next->SetRecord(true);
    se->run(std::min(nrep + 1, nfile));
    in->PushBackEvents(next->NRecorded());
    next->SetRecord(false);
  }

  const int nlearn = 50;
  repair->SetLearnOnly(true);
  se->run(nlearn);
  in->PushBackEvents(repair->NLearned());
  repair->SetLearnOnly(false);
  se->run(nrep);
  se->End();
  delete se;
  gSystem->Exit(0);
}
