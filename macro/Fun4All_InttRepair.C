// Runs the INTT repair on the 8 INTT streaming DSTs of one segment, then the INTT hit unpacking and
// clustering, and writes a DST.
// filelist: the DST_STREAMING_EVENT_intt0..7 files of one segment, one file per line.
// usage: root -l -b -q 'Fun4All_InttRepair.C("intt.list", "DST_INTT_REPAIRED.root", 1000)'
#include <GlobalVariables.C>

#include <Trkr_Clustering.C>

#include <inttrepair/InttRepairReco.h>

#include <ffamodules/CDBInterface.h>
#include <ffamodules/FlagHandler.h>

#include <fun4all/Fun4AllDstInputManager.h>
#include <fun4all/Fun4AllDstOutputManager.h>
#include <fun4all/Fun4AllRunNodeInputManager.h>
#include <fun4all/Fun4AllServer.h>
#include <fun4all/Fun4AllSyncManager.h>
#include <fun4all/Fun4AllUtils.h>

#include <phool/recoConsts.h>

#include <fstream>
#include <string>

R__LOAD_LIBRARY(libfun4all.so)
R__LOAD_LIBRARY(libffamodules.so)
R__LOAD_LIBRARY(libmvtx.so)
R__LOAD_LIBRARY(libintt.so)
R__LOAD_LIBRARY(libtpc.so)
R__LOAD_LIBRARY(libmicromegas.so)
R__LOAD_LIBRARY(libInttRepair.so)

void Fun4All_InttRepair(const std::string &filelist = "intt.list",
                        const std::string &outfile = "DST_INTT_REPAIRED.root",
                        const int nevents = 0,
                        const bool step1 = true,
                        const bool step2 = true,
                        const bool step3 = true)
{
  gSystem->Load("libg4dst.so");
  auto *se = Fun4AllServer::instance();
  se->Verbosity(0);
  auto *rc = recoConsts::instance();

  std::ifstream list(filelist);
  std::string file;
  int nfile = 0;
  while (std::getline(list, file))
  {
    if (file.empty())
    {
      continue;
    }
    if (nfile == 0)
    {
      const std::pair<int, int> runseg = Fun4AllUtils::GetRunSegment(file);
      rc->set_IntFlag("RUNNUMBER", runseg.first);
      rc->set_uint64Flag("TIMESTAMP", runseg.first);
    }
    auto *in = new Fun4AllDstInputManager("DSTin" + std::to_string(nfile));
    in->fileopen(file);
    se->registerInputManager(in);
    nfile++;
  }

  Enable::CDB = true;
  rc->set_StringFlag("CDB_GLOBALTAG", "newcdbtag");
  se->registerSubsystem(new FlagHandler());

  auto *geo = new Fun4AllRunNodeInputManager("GeoIn");
  geo->AddFile(CDBInterface::instance()->getUrl("Tracking_Geometry"));
  se->registerInputManager(geo);

  // the repair must run before the INTT hit unpacking
  auto *repair = new InttRepairReco();
  repair->SetDoStep1(step1);
  repair->SetDoStep2(step2);
  repair->SetDoStep3(step3);
  se->registerSubsystem(repair);

  for (int server = 0; server < 8; server++)
  {
    Intt_HitUnpacking(std::to_string(server));
  }
  Intt_Clustering();

  auto *out = new Fun4AllDstOutputManager("DSTout", outfile);
  se->registerOutputManager(out);

  // learning pass: the first 50 events only find the state of each half-ladder, nothing is written.
  // Then all inputs go back to the first event and the job runs from there with the repair.
  const int nlearn = 50;
  repair->SetLearnOnly(true);
  se->run(nlearn);
  se->getSyncManager()->PushBackInputMgrsEvents(repair->NLearned());
  repair->SetLearnOnly(false);
  se->run(nevents);
  se->End();
  delete se;
  gSystem->Exit(0);
}
