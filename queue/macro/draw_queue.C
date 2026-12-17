// draw_queue.C: one half-ladder of run 79516, in the layout of the colleague's pages: cluster rate,
// mean cluster phi size and hit rate versus GL1 BCO and their distributions, for TB = any and TB = 0.
// Left: InttStrobeRepair, right: InttStrobeRepair with queue.
//   versus GL1 BCO: the files are put in NBIN equal bins of the GL1 BCO of their first event; per bin
//     rate = number in the files of the bin / sum of their times from the first to the last trigger
//     mean cluster phi size = sum of the cluster phi sizes / number of clusters, in the files of the bin
//   distributions: one entry per file, same definitions per file
// Inputs: count_q0_<seg>.root and count_q1_<seg>.root of Fun4All_Queue.C.
// usage: root -l -b -q 'draw_queue.C(43)'
#include "/sphenix/user/jpark4/Utility/commonUtility.h"
#include "/sphenix/user/jpark4/Utility/Style_jaebeom.h"

#include <TCanvas.h>
#include <TFile.h>
#include <TGraph.h>
#include <TH1D.h>
#include <TLatex.h>
#include <TPad.h>
#include <TStyle.h>
#include <TSystem.h>
#include <TTree.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace
{
  const char *DIR = "/sphenix/user/jpark4/Analysis/InttRepair/pp79516_queue";
  const double FBCO = 9.383e6;                      // crossings per second
  const double GL1HIGH = 795. * 1099511627776.;     // upper bits of the GL1 BCO in this run (795 x 2^40)
  const int NBIN = 100;                             // GL1 BCO bins of the rows versus GL1 BCO

  struct FileData
  {
    double x{0};
    std::array<double, 2> crate{}, size{}, hrate{};  // [0] TB = any, [1] TB = 0
    double T{0};                                       // time from the first to the last trigger [s]
    std::array<double, 2> nclus{}, nsize{}, nhit{};   // numbers in the file
    long nev{0};
    long state_m1{0};
    long added{0};
    std::array<long, 4> queue{};
  };

  bool read(const std::string &name, int hl, FileData &d)
  {
    TFile *f = TFile::Open(name.c_str());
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
    Long64_t nev, nhit[2][112], nclus[2][112], size[2][112], nstate[4][112], added[112], queue[4][112];
    ULong64_t g0, g1;
    t->SetBranchAddress("nev", &nev);
    t->SetBranchAddress("gl1first", &g0);
    t->SetBranchAddress("gl1last", &g1);
    t->SetBranchAddress("nhit", nhit);
    t->SetBranchAddress("nclus", nclus);
    t->SetBranchAddress("size", size);
    t->SetBranchAddress("nstate", nstate);
    t->SetBranchAddress("added", added);
    t->SetBranchAddress("queue", queue);
    t->GetEntry(0);
    f->Close();
    const double T = (double) (g1 - g0) / FBCO;
    if (nev < 2 || T <= 0)
    {
      return false;
    }
    d.x = GL1HIGH + (double) g0;
    for (int k = 0; k < 2; k++)
    {
      d.crate[k] = nclus[k][hl] / T;
      d.size[k] = nclus[k][hl] > 0 ? (double) size[k][hl] / nclus[k][hl] : 0;
      d.hrate[k] = nhit[k][hl] / T;
      d.nclus[k] = nclus[k][hl];
      d.nsize[k] = size[k][hl];
      d.nhit[k] = nhit[k][hl];
    }
    d.T = T;
    d.nev = nev;
    d.state_m1 = nstate[0][hl] + nstate[2][hl];
    d.added = added[hl];
    for (int r = 0; r < 4; r++)
    {
      d.queue[r] = queue[r][hl];
    }
    return true;
  }

  void style_axes(TH1 *h, const char *xt, const char *yt)
  {
    h->SetTitle("");
    h->GetXaxis()->SetTitle(xt);
    h->GetYaxis()->SetTitle(yt);
    for (TAxis *a : {h->GetXaxis(), h->GetYaxis()})
    {
      a->SetTitleFont(43);
      a->SetTitleSize(16);
      a->SetLabelFont(43);
      a->SetLabelSize(14);
      a->CenterTitle();
      a->SetNdivisions(505);
    }
    h->GetXaxis()->SetTitleOffset(2.3);
    h->GetYaxis()->SetTitleOffset(2.9);
  }

  TPad *pad(const char *name, double x1, double y1, double x2, double y2)
  {
    auto *p = new TPad(name, "", std::max(0., x1), std::max(0., y1), std::min(1., x2), std::min(1., y2));
    p->SetLeftMargin(0.25);
    p->SetRightMargin(0.10);
    p->SetTopMargin(0.13);
    p->SetBottomMargin(0.25);
    p->SetTicks(1, 1);
    p->Draw();
    p->cd();
    return p;
  }

  void panel_title(const char *s)
  {
    TLatex l;
    l.SetNDC();
    l.SetTextFont(43);
    l.SetTextSize(16);
    l.SetTextAlign(22);
    l.DrawLatex(0.58, 0.94, s);
  }
}  // namespace

void draw_queue(const int hl = 43, const char *hlname = "L3 #phi=0 s/n=0, FELIX 3 channel 1", const char *tag = "L3phi0_s0")
{
  gStyle->SetEndErrorSize(0);
  gStyle->SetOptStat(0);
  gStyle->SetPaperSize(26, 16.1);  // same shape as the 2100 x 1300 canvas
  gSystem->mkdir(Form("%s/plots", DIR), true);

  // files with both versions
  std::vector<FileData> v[2];
  std::ifstream ifs(Form("%s/macro/jobs.list", DIR));
  int seg, q;
  std::vector<int> segs;
  while (ifs >> seg >> q)
  {
    if (q == 0)
    {
      segs.push_back(seg);
    }
  }
  int nmissing = 0;
  for (const int s : segs)
  {
    FileData d0, d1;
    if (!read(Form("%s/out/scan/count_q0_%05d.root", DIR, s), hl, d0) || !read(Form("%s/out/scan/count_q1_%05d.root", DIR, s), hl, d1))
    {
      nmissing++;
      continue;
    }
    v[0].push_back(d0);
    v[1].push_back(d1);
  }
  const int nf = v[0].size();
  std::printf("files with both versions: %d, missing: %d\n", nf, nmissing);

  // numbers for the text: files where the half-ladder is shifted in all events
  long ev_shift = 0, added = 0;
  std::array<long, 4> qsum{};
  std::vector<int> shifted(nf, 0);
  for (int i = 0; i < nf; i++)
  {
    shifted[i] = (v[1][i].state_m1 == v[1][i].nev);
    if (shifted[i])
    {
      ev_shift += v[1][i].nev;
      added += v[1][i].added;
      for (int r = 0; r < 4; r++)
      {
        qsum[r] += v[1][i].queue[r];
      }
    }
  }
  std::printf("shifted in all events: %d files, %ld events; queue: found %ld, no next event %ld, gap %ld, no later word %ld; hits made %ld\n",
              (int) std::count(shifted.begin(), shifted.end(), 1), ev_shift, qsum[0], qsum[1], qsum[2], qsum[3], added);
  // dip: TB = any hit rate and cluster rate of a shifted file over the mean of the nearest not shifted file before and after it
  for (int k = 0; k < 2; k++)
  {
    double sh = 0, sc = 0;
    int n = 0;
    for (int i = 0; i < nf; i++)
    {
      if (!shifted[i])
      {
        continue;
      }
      int a = i - 1, b = i + 1;
      while (a >= 0 && shifted[a]) a--;
      while (b < nf && shifted[b]) b++;
      if (a < 0 || b >= nf)
      {
        continue;
      }
      sh += v[k][i].hrate[0] / (0.5 * (v[k][a].hrate[0] + v[k][b].hrate[0]));
      sc += v[k][i].crate[0] / (0.5 * (v[k][a].crate[0] + v[k][b].crate[0]));
      n++;
    }
    std::printf("%s: shifted file / nearest not shifted files, TB = any: hit rate %.3f, cluster rate %.3f (%d files)\n",
                k == 0 ? "InttStrobeRepair" : "InttStrobeRepair with queue", sh / n, sc / n, n);
  }

  // common ranges
  double xmin = 1e300, xmax = 0;
  std::array<double, 2> cmax{}, smax{}, hmax{};
  for (int k = 0; k < 2; k++)
  {
    for (const FileData &d : v[k])
    {
      xmin = std::min(xmin, d.x);
      xmax = std::max(xmax, d.x);
      for (int b = 0; b < 2; b++)
      {
        cmax[b] = std::max(cmax[b], d.crate[b]);
        smax[b] = std::max(smax[b], d.size[b]);
        hmax[b] = std::max(hmax[b], d.hrate[b]);
      }
    }
  }
  const double dx = 0.03 * (xmax - xmin);

  auto *c = new TCanvas("c", "", 2100, 1300);
  c->cd();
  TLatex top;
  top.SetNDC();
  top.SetTextFont(43);
  top.SetTextSize(22);
  top.DrawLatex(0.01, 0.970, "#bf{#it{sPHENIX}} Internal");
  top.SetTextSize(18);
  top.DrawLatex(0.12, 0.970, Form("p+p#kern[0.2]{#sqrt{s}} = 200 GeV, run 79516  |  %s  |  %d DST_COMBINED files  |  versus GL1 BCO: average over the files in each of %d bins", hlname, nf, NBIN));
  top.SetTextSize(22);
  top.SetTextAlign(21);
  top.DrawLatex(0.25, 0.935, "InttStrobeRepair");
  top.DrawLatex(0.75, 0.935, "InttStrobeRepair with queue");

  const char *qname[3] = {"Cluster rate", "Mean cluster #phi size", "Hit rate"};
  const char *qunit[3] = {"Cluster rate [clusters/s]", "Mean cluster #phi size", "Hit rate [hits/s]"};
  const char *tbname[2] = {"TB = any", "TB = 0"};
  const int col[2] = {kBlue + 1, kRed + 1};
  const int fill[2] = {kBlue - 9, kRed - 9};
  const double ytop = 0.92;
  const double rowh = ytop / 4;
  int ip = 0;
  for (int k = 0; k < 2; k++)
  {
    const double x0 = 0.5 * k;
    for (int b = 0; b < 2; b++)
    {
      for (int iq = 0; iq < 3; iq++)
      {
        const double ymax = 1.25 * (iq == 0 ? cmax[b] : iq == 1 ? smax[b] : hmax[b]);
        std::vector<double> xs, ys;
        for (const FileData &d : v[k])
        {
          xs.push_back(d.x);
          ys.push_back(iq == 0 ? d.crate[b] : iq == 1 ? d.size[b] : d.hrate[b]);
        }
        const double px1 = x0 + 0.5 * iq / 3;
        const double px2 = x0 + 0.5 * (iq + 1) / 3;

        // versus GL1 BCO: average over the files of each bin
        c->cd();
        double py2 = ytop - rowh * (2 * b);
        pad(Form("p%d", ip++), px1, py2 - rowh, px2, py2);
        auto *fr = new TH1D(Form("fr%d", ip), "", NBIN, xmin - dx, xmax + dx);
        std::vector<double> num(NBIN + 2, 0), den(NBIN + 2, 0);
        for (const FileData &d : v[k])
        {
          const int ib = fr->FindBin(d.x);
          num[ib] += (iq == 0 ? d.nclus[b] : iq == 1 ? d.nsize[b] : d.nhit[b]);
          den[ib] += (iq == 1 ? d.nclus[b] : d.T);
        }
        int nempty = 0;
        for (int ib = 1; ib <= NBIN; ib++)
        {
          if (den[ib] > 0)
          {
            fr->SetBinContent(ib, num[ib] / den[ib]);
          }
          else
          {
            nempty++;
          }
        }
        if (k == 0 && b == 0 && iq == 0)
        {
          std::printf("GL1 BCO bins without a file: %d of %d\n", nempty, NBIN);
        }
        fr->SetMinimum(0);
        fr->SetMaximum(ymax);
        style_axes(fr, "GL1 BCO of the first event of the file", qunit[iq]);
        fr->Draw("AXIS");
        // step line over the bins with files; no line over the bins without a file
        int ib = 1;
        while (ib <= NBIN)
        {
          if (den[ib] <= 0)
          {
            ib++;
            continue;
          }
          auto *g = new TGraph();
          while (ib <= NBIN && den[ib] > 0)
          {
            g->AddPoint(fr->GetXaxis()->GetBinLowEdge(ib), fr->GetBinContent(ib));
            g->AddPoint(fr->GetXaxis()->GetBinUpEdge(ib), fr->GetBinContent(ib));
            ib++;
          }
          g->SetLineColor(col[b]);
          g->SetLineWidth(2);
          g->Draw("L same");
        }
        panel_title(Form("%s (%s)", qname[iq], tbname[b]));

        // distribution
        c->cd();
        py2 = ytop - rowh * (2 * b + 1);
        pad(Form("p%d", ip++), px1, py2 - rowh, px2, py2);
        auto *h = new TH1D(Form("h%d", ip), "", 60, 0, ymax);
        for (const double y : ys)
        {
          h->Fill(y);
        }
        style_axes(h, qunit[iq], "Files");
        h->SetLineColor(col[b]);
        h->SetFillColor(fill[b]);
        h->SetMaximum(1.25 * h->GetMaximum());
        h->Draw("HIST");
        panel_title(Form("%s (%s)", qname[iq], tbname[b]));
      }
    }
  }
  const std::string out = Form("%s/plots/queue_%s.pdf", DIR, tag);
  c->SaveAs(out.c_str());
}
