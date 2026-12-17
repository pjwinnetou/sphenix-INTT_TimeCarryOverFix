// draw_queue_proof.C: does the queue help? Two plots for one half-ladder of run 79516.
//   plot 1: per file, TB = any hits with queue / TB = any hits without queue, versus the GL1 BCO of the
//           first event of the file. Files are split by how many of their events have the half-ladder shifted.
//   plot 2: for each file shifted in all events, TB = any hits per event divided by the mean of the
//           nearest files before and after it with no shifted event; without queue and with queue.
// Inputs: count_q0_<seg>.root (InttStrobeRepair) and count_q1_<seg>.root (InttStrobeRepair with queue).
// usage: root -l -b -q 'draw_queue_proof.C(43)'
#include "/sphenix/user/jpark4/Utility/commonUtility.h"
#include "/sphenix/user/jpark4/Utility/Style_jaebeom.h"

#include <TCanvas.h>
#include <TFile.h>
#include <TGraph.h>
#include <TH1D.h>
#include <TLegend.h>
#include <TLine.h>
#include <TStyle.h>
#include <TSystem.h>
#include <TTree.h>

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <vector>

namespace
{
  const char *DIR = "/sphenix/user/jpark4/Analysis/InttRepair/pp79516_queue";
  const double GL1HIGH = 795. * 1099511627776.;  // upper bits of the GL1 BCO in this run (795 x 2^40)

  struct F
  {
    double x{0};
    long nev{0}, shifted{0};
    double hits{0};
  };

  bool read(const char *name, int hl, F &d)
  {
    TFile *f = TFile::Open(name);
    if (!f || f->IsZombie())
    {
      return false;
    }
    auto *t = (TTree *) f->Get("f");
    if (!t || t->GetEntries() != 1)
    {
      f->Close();
      return false;
    }
    Long64_t nev, nhit[2][112], nstate[4][112];
    ULong64_t g0;
    t->SetBranchAddress("nev", &nev);
    t->SetBranchAddress("gl1first", &g0);
    t->SetBranchAddress("nhit", nhit);
    t->SetBranchAddress("nstate", nstate);
    t->GetEntry(0);
    f->Close();
    if (nev < 2)
    {
      return false;
    }
    d.x = GL1HIGH + (double) g0;
    d.nev = nev;
    d.shifted = nstate[0][hl] + nstate[2][hl];  // events in state -1 or +1
    d.hits = nhit[0][hl];                       // TB = any
    return true;
  }

  void header(const char *hlname, const char *what)
  {
    drawText("#bf{#it{sPHENIX}} Internal", 0.20, 0.885, kBlack, 20);
    drawText("p+p #sqrt{s} = 200 GeV, run 79516", 0.20, 0.840, kBlack, 17);
    drawText(Form("%s, %s", hlname, what), 0.20, 0.800, kBlack, 17);
  }
}  // namespace

void draw_queue_proof(const int hl = 43, const char *hlname = "L3 #phi=0 s/n=0", const char *tag = "L3phi0_s0")
{
  gStyle->SetOptStat(0);
  gStyle->SetEndErrorSize(0);
  gStyle->SetPadTickX(1);
  gStyle->SetPadTickY(1);
  gStyle->SetPaperSize(20, 20 * 600. / 700.);  // same shape as the 700 x 600 canvas
  gSystem->mkdir(Form("%s/plots", DIR), true);

  std::vector<F> v0, v1;
  std::ifstream ifs(Form("%s/macro/jobs.list", DIR));
  int seg, q;
  while (ifs >> seg >> q)
  {
    F a, b;
    if (q == 0 && read(Form("%s/out/scan/count_q0_%05d.root", DIR, seg), hl, a) && read(Form("%s/out/scan/count_q1_%05d.root", DIR, seg), hl, b))
    {
      v0.push_back(a);
      v1.push_back(b);
    }
  }
  const int nf = v0.size();

  // ---------- plot 1: hits with queue / hits without queue, per file
  auto *gnone = new TGraph();
  auto *gpart = new TGraph();
  auto *gall = new TGraph();
  double rmax = 1, rmin = 1, sall = 0;
  int nall = 0;
  for (int i = 0; i < nf; i++)
  {
    if (v0[i].hits <= 0)
    {
      continue;
    }
    const double r = v1[i].hits / v0[i].hits;
    rmax = std::max(rmax, r);
    rmin = std::min(rmin, r);
    if (v0[i].shifted == 0)
    {
      gnone->AddPoint(v0[i].x, r);
    }
    else if (v0[i].shifted == v0[i].nev)
    {
      gall->AddPoint(v0[i].x, r);
      sall += r;
      nall++;
    }
    else
    {
      gpart->AddPoint(v0[i].x, r);
    }
  }
  std::printf("files %d: no shifted event %d (ratio %.4f..%.4f overall), some events shifted %d, all events shifted %d (mean ratio %.4f)\n",
              nf, gnone->GetN(), rmin, rmax, gpart->GetN(), nall, sall / nall);
  double nmin = 1e9, nmax = -1e9;
  for (int i = 0; i < gnone->GetN(); i++)
  {
    nmin = std::min(nmin, gnone->GetPointY(i));
    nmax = std::max(nmax, gnone->GetPointY(i));
  }
  std::printf("files with no shifted event: ratio %.6f..%.6f\n", nmin, nmax);

  auto *c1 = new TCanvas("c1", "", 700, 600);
  c1->SetLeftMargin(0.15);
  c1->SetRightMargin(0.10);
  c1->SetTopMargin(0.06);
  c1->SetBottomMargin(0.13);
  double xmin = 1e300, xmax = 0;
  for (const F &d : v0)
  {
    xmin = std::min(xmin, d.x);
    xmax = std::max(xmax, d.x);
  }
  const double dx = 0.04 * (xmax - xmin);
  auto *fr = new TH1D("fr1", "", 10, xmin - dx, xmax + dx);
  fr->SetMinimum(0.99);
  fr->SetMaximum(1.0 + 2.4 * (rmax - 1.0));
  fr->GetXaxis()->SetTitle("GL1 BCO of the first event of the file");
  fr->GetYaxis()->SetTitle("TB = any hits: with queue / without queue");
  fr->GetXaxis()->SetNdivisions(505);
  fr->GetYaxis()->SetNdivisions(505);
  fr->GetXaxis()->CenterTitle();
  fr->GetYaxis()->CenterTitle();
  fr->GetYaxis()->SetTitleOffset(1.5);
  fr->Draw("AXIS");
  TLine one;
  one.SetLineStyle(2);
  one.SetLineColor(kGray + 2);
  one.DrawLine(xmin - dx, 1, xmax + dx, 1);
  SetGraphStyle(gnone, 4, 0);
  SetGraphStyle(gpart, 1, 2);
  SetGraphStyle(gall, 0, 1);
  for (TGraph *g : {gnone, gpart, gall})
  {
    g->SetMarkerSize(g == gpart ? 1.1 : 0.7);
    g->Draw("P same");
  }
  header(hlname, Form("%d DST_COMBINED files", nf));
  auto *l1 = new TLegend(0.20, 0.60, 0.70, 0.77);
  SetLegendStyle(l1);
  l1->SetTextFont(43);
  l1->SetTextSize(16);
  l1->AddEntry(gall, Form("shifted in all events (%d files)", gall->GetN()), "p");
  l1->AddEntry(gpart, Form("shifted in some events (%d file%s)", gpart->GetN(), gpart->GetN() == 1 ? "" : "s"), "p");
  l1->AddEntry(gnone, Form("no shifted event (%d files)", gnone->GetN()), "p");
  l1->Draw();
  c1->Print(Form("%s/plots/queue_proof_added_%s.pdf", DIR, tag));

  // ---------- plot 2: hits per event of a file shifted in all events / nearest files with no shifted event
  auto *h0 = new TH1D("h0", "", 30, 0.80, 1.10);
  auto *h1 = new TH1D("h1", "", 30, 0.80, 1.10);
  double s0 = 0, s1 = 0;
  int n = 0;
  for (int i = 0; i < nf; i++)
  {
    if (v0[i].shifted != v0[i].nev)
    {
      continue;
    }
    int a = i - 1, b = i + 1;
    while (a >= 0 && v0[a].shifted != 0) a--;
    while (b < nf && v0[b].shifted != 0) b++;
    if (a < 0 || b >= nf)
    {
      continue;
    }
    const double ref = 0.5 * (v0[a].hits / v0[a].nev + v0[b].hits / v0[b].nev);
    const double r0 = v0[i].hits / v0[i].nev / ref;
    const double r1 = v1[i].hits / v1[i].nev / ref;
    h0->Fill(r0);
    h1->Fill(r1);
    s0 += r0;
    s1 += r1;
    n++;
  }
  std::printf("plot 2: %d files; mean without queue %.3f, with queue %.3f; overflow/underflow %g/%g %g/%g\n", n, s0 / n, s1 / n,
              h0->GetBinContent(31), h0->GetBinContent(0), h1->GetBinContent(31), h1->GetBinContent(0));

  auto *c2 = new TCanvas("c2", "", 700, 600);
  c2->SetLeftMargin(0.15);
  c2->SetRightMargin(0.06);
  c2->SetTopMargin(0.06);
  c2->SetBottomMargin(0.13);
  SetHistStyle(h0, 2, 0);
  SetHistStyle(h1, 1, 0);
  h0->SetMaximum(2.0 * std::max(h0->GetMaximum(), h1->GetMaximum()));
  h0->SetMinimum(0);
  h0->GetXaxis()->SetTitle("Hits per event: shifted file / files with no shifted event");
  h0->GetYaxis()->SetTitle("Files shifted in all events");
  h0->GetXaxis()->SetNdivisions(505);
  h0->GetYaxis()->SetNdivisions(505);
  h0->GetYaxis()->SetTitleOffset(1.5);
  h0->GetXaxis()->SetLabelOffset(0.015);  // keeps the x label 0.8 clear of the y label 0
  h0->Draw("HIST");
  h1->Draw("HIST same");
  TLine l;
  l.SetLineStyle(2);
  l.SetLineColor(kGray + 2);
  l.DrawLine(1, 0, 1, 0.55 * h0->GetMaximum());  // ends below the legend
  header(hlname, Form("TB = any, %d files shifted in all events", n));
  auto *l2 = new TLegend(0.20, 0.64, 0.70, 0.77);
  SetLegendStyle(l2);
  l2->SetTextFont(43);
  l2->SetTextSize(16);
  l2->AddEntry(h0, Form("InttStrobeRepair, mean %.3f", s0 / n), "l");
  l2->AddEntry(h1, Form("InttStrobeRepair with queue, mean %.3f", s1 / n), "l");
  l2->Draw();
  c2->Print(Form("%s/plots/queue_proof_dip_%s.pdf", DIR, tag));
}
