/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <ir/geometry/GeoCryostatCreator.h>
#include <ir/simulation/SensitiveDetector.h>
#include <simulation/background/BkgSensitiveDetector.h>

#include <geometry/Materials.h>
#include <geometry/CreatorFactory.h>
#include <geometry/utilities.h>
#include <framework/gearbox/Unit.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <boost/algorithm/string.hpp>

#include <G4LogicalVolume.hh>
#include <G4PVPlacement.hh>
#include <G4PhysicalVolumeStore.hh>

//Shapes
#include <G4Box.hh>
#include <G4Trd.hh>
#include <G4Tubs.hh>
#include <G4Polycone.hh>
#include <G4EllipticalTube.hh>
#include <G4UnionSolid.hh>
#include <G4IntersectionSolid.hh>
#include <G4SubtractionSolid.hh>
#include <G4TessellatedSolid.hh>
#include <G4TriangularFacet.hh>
#include <G4UserLimits.hh>

using namespace std;

namespace Belle2 {


  using namespace geometry;

  namespace ir {

    static G4VSolid* clipAgainstBeamPipeShields(G4VSolid* solid, const G4Transform3D& motherTransform,
                                                const std::vector<std::string>& shieldNames)
    {
      if (!solid) return solid;
      G4PhysicalVolumeStore* store = G4PhysicalVolumeStore::GetInstance();
      if (!store) return solid;

      for (const std::string& name : shieldNames) {
        G4VPhysicalVolume* pv = store->GetVolume(name, false);
        if (pv && pv->GetLogicalVolume() && pv->GetLogicalVolume()->GetSolid()) {
          G4VSolid* shieldSolid = pv->GetLogicalVolume()->GetSolid();
          G4Transform3D pvTransform(pv->GetObjectRotationValue(), pv->GetObjectTranslation());
          G4Transform3D relTransform = motherTransform.inverse() * pvTransform;
          solid = new G4SubtractionSolid(solid->GetName() + "_sub_" + name, solid, shieldSolid, relTransform);
        }
      }
      return solid;
    }

    static G4TessellatedSolid* makeEllipticalLoft(const std::string& name, const std::vector<std::array<double, 3>>& rings,
                                                  int nPhi = 180)
    {
      auto* solid = new G4TessellatedSolid(name);
      auto pt = [&](size_t k, int i) {
        double t = 2 * M_PI * (i % nPhi) / nPhi;
        return G4ThreeVector(rings[k][1] * cos(t), rings[k][2] * sin(t), rings[k][0]);
      };
      const size_t last = rings.size() - 1;
      for (size_t k = 0; k < last; ++k) {
        for (int i = 0; i < nPhi; ++i) {
          solid->AddFacet(new G4TriangularFacet(pt(k, i), pt(k, i + 1), pt(k + 1, i + 1), ABSOLUTE));
          solid->AddFacet(new G4TriangularFacet(pt(k, i), pt(k + 1, i + 1), pt(k + 1, i), ABSOLUTE));
        }
      }
      const G4ThreeVector c0(0, 0, rings[0][0]), c1(0, 0, rings[last][0]);
      for (int i = 0; i < nPhi; ++i) {
        solid->AddFacet(new G4TriangularFacet(c0, pt(0, i + 1), pt(0, i), ABSOLUTE));
        solid->AddFacet(new G4TriangularFacet(c1, pt(last, i), pt(last, i + 1), ABSOLUTE));
      }
      solid->SetSolidClosed(true);
      return solid;
    }

    static G4TessellatedSolid* makeEllipticalShell(const std::string& name, const std::vector<std::array<double, 3>>& rings,
                                                   double t, int nPhi = 120)
    {
      auto* solid = new G4TessellatedSolid(name);
      auto pt = [&](size_t k, int i, double d) {
        double a = 2 * M_PI * (i % nPhi) / nPhi;
        return G4ThreeVector((rings[k][1] + d) * cos(a), (rings[k][2] + d) * sin(a), rings[k][0]);
      };
      const size_t last = rings.size() - 1;
      for (size_t k = 0; k < last; ++k) {
        for (int i = 0; i < nPhi; ++i) {
          solid->AddFacet(new G4TriangularFacet(pt(k, i, t), pt(k, i + 1, t), pt(k + 1, i + 1, t), ABSOLUTE));
          solid->AddFacet(new G4TriangularFacet(pt(k, i, t), pt(k + 1, i + 1, t), pt(k + 1, i, t), ABSOLUTE));
          solid->AddFacet(new G4TriangularFacet(pt(k, i + 1, 0), pt(k, i, 0), pt(k + 1, i + 1, 0), ABSOLUTE));
          solid->AddFacet(new G4TriangularFacet(pt(k + 1, i + 1, 0), pt(k, i, 0), pt(k + 1, i, 0), ABSOLUTE));
        }
      }
      for (int i = 0; i < nPhi; ++i) {
        solid->AddFacet(new G4TriangularFacet(pt(0, i, 0), pt(0, i + 1, 0), pt(0, i + 1, t), ABSOLUTE));
        solid->AddFacet(new G4TriangularFacet(pt(0, i, 0), pt(0, i + 1, t), pt(0, i, t), ABSOLUTE));
        solid->AddFacet(new G4TriangularFacet(pt(last, i + 1, 0), pt(last, i, 0), pt(last, i, t), ABSOLUTE));
        solid->AddFacet(new G4TriangularFacet(pt(last, i + 1, 0), pt(last, i, t), pt(last, i + 1, t), ABSOLUTE));
      }
      solid->SetSolidClosed(true);
      return solid;
    }

    static G4TessellatedSolid* makeBackingSolid(const std::string& name, const std::vector<std::array<double, 4>>& rings,
                                                int nPhi = 120)
    {
      auto* solid = new G4TessellatedSolid(name);
      auto in = [&](size_t k, int i) {
        double a = 2 * M_PI * (i % nPhi) / nPhi;
        return G4ThreeVector(rings[k][1] * cos(a), rings[k][2] * sin(a), rings[k][0]);
      };
      auto out = [&](size_t k, int i) {
        double a = 2 * M_PI * (i % nPhi) / nPhi;
        return G4ThreeVector(rings[k][3] * cos(a), rings[k][3] * sin(a), rings[k][0]);
      };
      const size_t last = rings.size() - 1;
      for (size_t k = 0; k < last; ++k) {
        for (int i = 0; i < nPhi; ++i) {
          solid->AddFacet(new G4TriangularFacet(out(k, i), out(k, i + 1), out(k + 1, i + 1), ABSOLUTE));
          solid->AddFacet(new G4TriangularFacet(out(k, i), out(k + 1, i + 1), out(k + 1, i), ABSOLUTE));
          solid->AddFacet(new G4TriangularFacet(in(k, i + 1), in(k, i), in(k + 1, i + 1), ABSOLUTE));
          solid->AddFacet(new G4TriangularFacet(in(k + 1, i + 1), in(k, i), in(k + 1, i), ABSOLUTE));
        }
      }
      for (int i = 0; i < nPhi; ++i) {
        solid->AddFacet(new G4TriangularFacet(in(0, i), in(0, i + 1), out(0, i + 1), ABSOLUTE));
        solid->AddFacet(new G4TriangularFacet(in(0, i), out(0, i + 1), out(0, i), ABSOLUTE));
        solid->AddFacet(new G4TriangularFacet(in(last, i + 1), in(last, i), out(last, i), ABSOLUTE));
        solid->AddFacet(new G4TriangularFacet(in(last, i + 1), out(last, i), out(last, i + 1), ABSOLUTE));
      }
      solid->SetSolidClosed(true);
      return solid;
    }

    static void placeLERSleeveBore(const std::string& name, G4LogicalVolume* sleeve, int side, double zFlatEnd, double zTaperEnd)
    {
      if (!sleeve || sleeve->GetSolid()->Inside(G4ThreeVector(0, 0, side * 800.0)) != kInside) return;
      G4Material* vac = Materials::get("Vacuum");
      auto ring = [&](double z, double H, double V) { return std::array<double, 3> {side * z, H, V}; };
      auto ordered = [&](std::array<double, 3> r1, std::array<double, 3> r2) {
        return side > 0 ? std::vector<std::array<double, 3>> {r1, r2} : std::vector<std::array<double, 3>> {r2, r1};
      };
      double hF = 10.5, vF = 13.5, dST = 60.0;
      const char* sidesEnv = std::getenv("LER_QC1_BORE_SIDES");
      if (!sidesEnv || std::string(sidesEnv).find(side > 0 ? 'R' : 'L') != std::string::npos) {
        if (const char* e = std::getenv("LER_QC1_BORE_HF")) hF = atof(e);
        if (const char* e = std::getenv("LER_QC1_BORE_VF")) vF = atof(e);
        if (const char* e = std::getenv("LER_QC1_BORE_DST")) dST = atof(e);
      }
      if (hF != 10.5 || vF != 13.5 || dST != 60.0)
        B2WARNING("GeoCryostatCreator: " << name << " LER QC1 bore " << hF << " x " << vF << " mm, H-taper start moved by "
                  << dST << " mm towards the IP");
      G4VSolid* ipTaper = makeEllipticalLoft("geo_elp_" + name + "_ipTaper", ordered(ring(334.26, 8.0, 8.0), ring(642.0, hF, vF)), 120);
      const char* stepEnv = std::getenv("LER_QC1_HSTEP");
      const bool hStep = stepEnv && std::string(stepEnv) == "1";
      const double zHFlatEnd = zFlatEnd - dST;
      const double zFlat = hStep ? zTaperEnd : zHFlatEnd;
      G4VSolid* flat = new G4EllipticalTube("geo_elp_" + name + "_flat", hF, vF, (zFlat - 642.0) / 2.);
      std::vector<std::pair<G4VSolid*, double>> parts = {{ipTaper, 0.0}, {flat, side* (zFlat + 642.0) / 2.}};
      if (hStep) {
        B2WARNING("GeoCryostatCreator: LER_QC1_HSTEP=1 -> " << name << " outer H-taper replaced by a step at |z|=" << zTaperEnd << " mm");
      } else {
        const char* q2Env = std::getenv("LER_Q2_TAPER");
        const bool clean = side > 0 && q2Env && atof(q2Env) == -1.0 &&
                           (!sidesEnv || std::string(sidesEnv).find('R') != std::string::npos);
        std::vector<std::array<double, 3>> rings = {ring(zHFlatEnd, hF, vF)};
        if (clean) {
          auto hLine = [&](double z) { return hF + (22.4 - hF) * (z - zHFlatEnd) / (1262.0 - zHFlatEnd); };
          auto vProf = [&](double z) { return z <= zFlatEnd ? vF : vF + (15.0 - vF) * (z - zFlatEnd) / (zTaperEnd - zFlatEnd); };
          std::vector<double> zs = {zFlatEnd, zTaperEnd};
          const double knots[3] = {zHFlatEnd, zFlatEnd, zTaperEnd};
          for (int k = 0; k < 2; ++k) {
            const double a = knots[k], b = knots[k + 1], fa = hLine(a) - vProf(a), fb = hLine(b) - vProf(b);
            if (b > a && fa < 0 && fb > 0) zs.push_back(a + (b - a) * (-fa) / (fb - fa));
          }
          std::sort(zs.begin(), zs.end());
          for (double z : zs)
            if (z > zHFlatEnd) rings.push_back(ring(z, hLine(z), std::max(vProf(z), hLine(z))));
          B2WARNING("GeoCryostatCreator: " << name << " clean taper (LER_Q2_TAPER=-1): H " << hF << " -> 22.4 mm from |z|="
                    << zHFlatEnd << " to 1262 mm, " << hLine(zTaperEnd) << " mm round at |z|=" << zTaperEnd << " mm");
        } else {
          if (dST > 0.0)
            rings.push_back(ring(zFlatEnd, hF + (15.0 - hF) * (zFlatEnd - zHFlatEnd) / (zTaperEnd - zHFlatEnd), vF));
          rings.push_back(ring(zTaperEnd, 15.0, 15.0));
        }
        if (side < 0) std::reverse(rings.begin(), rings.end());
        parts.push_back({makeEllipticalLoft("geo_elp_" + name + "_outTaper", rings, 120), 0.0});
      }
      for (const auto& [solid, zc] : parts) {
        auto* logi = new G4LogicalVolume(solid, vac, "logi_" + solid->GetName());
        new G4PVPlacement(0, G4ThreeVector(0, 0, zc), logi, "phys_" + solid->GetName(), sleeve, false, 0);
      }

      std::vector<std::array<double, 3>> bore = {{334.26, 8.0, 8.0}, {642.0, hF, vF}, {zHFlatEnd, hF, vF}};
      if (dST > 0.0) bore.push_back({zFlatEnd, hF + (15.0 - hF) * (zFlatEnd - zHFlatEnd) / (zTaperEnd - zHFlatEnd), vF});
      bore.push_back({zTaperEnd, 15.0, 15.0});
      const char* surfEnv = std::getenv("LER_QC1_SURF_T");
      if (side > 0 && surfEnv && atof(surfEnv) > 0.0 && !hStep) {
        const double tS = atof(surfEnv), gapFlat = 2e-3,
                     gapTaper = 40e-3;
        const char* z0Env = std::getenv("LER_QC1_SURF_Z0");
        const char* z1Env = std::getenv("LER_QC1_SURF_Z1");
        const double z0 = z0Env ? atof(z0Env) : 642.0, z1 = z1Env ? atof(z1Env) : zTaperEnd - 1e-3;
        const char* smEnv = std::getenv("LER_QC1_SURF_MAT");
        std::vector<double> zs = {z0, z1};
        for (const auto& b : bore) if (b[0] > z0 && b[0] < z1) zs.push_back(b[0]);
        if (zHFlatEnd + 0.5 > z0 && zHFlatEnd + 0.5 < z1) zs.push_back(zHFlatEnd + 0.5);
        std::sort(zs.begin(), zs.end());
        std::vector<std::array<double, 3>> rings;
        for (double z : zs) {
          std::array<double, 3> b = bore.back();
          for (size_t k = 0; k + 1 < bore.size(); ++k)
            if (z >= bore[k][0] && z <= bore[k + 1][0]) {
              const double f = (z - bore[k][0]) / (bore[k + 1][0] - bore[k][0]);
              b = {z, bore[k][1] + f* (bore[k + 1][1] - bore[k][1]), bore[k][2] + f* (bore[k + 1][2] - bore[k][2])};
              break;
            }
          const double gap = z > zHFlatEnd ? gapTaper : gapFlat;
          rings.push_back({z, b[1] + gap, b[2] + gap});
        }
        auto* surf = makeEllipticalShell("geo_elp_" + name + "_surf", rings, tS, 360);
        auto* logi = new G4LogicalVolume(surf, Materials::get(smEnv && *smEnv ? smEnv : "W"), "logi_geo_elp_" + name + "_surf");
        new G4PVPlacement(0, G4ThreeVector(0, 0, 0), logi, "phys_geo_elp_" + name + "_surf", sleeve, false, 0);
        B2WARNING("GeoCryostatCreator: " << name << " inner " << tS << " mm of the wall in " << logi->GetMaterial()->GetName()
                  << ", |z| = " << z0 << " - " << z1 << " mm");
      }

      const char* backEnv = std::getenv("LER_QC1_BACK_SKIN");
      const char* backSidesEnv = std::getenv("LER_QC1_BACK_SIDES");
      const bool backHere = side > 0 || (backSidesEnv && std::string(backSidesEnv).find('L') != std::string::npos);
      if (backHere && backEnv && atof(backEnv) > 0.0 && !hStep) {
        const double skin = atof(backEnv), gap = 5e-3;
        const char* z0Env = std::getenv("LER_QC1_BACK_Z0");
        const double z0 = z0Env ? atof(z0Env) : 642.0;
        const char* bmEnv = std::getenv("LER_QC1_BACK_MAT");
        const std::vector<std::array<double, 2>> outer = {{395.8, 12.5}, {457.0, 13.99}, {518.0, 15.48}, {579.0, 16.96}, {642.0, 18.5},
          {1082.0, 18.5}, {1115.0, 18.32}, {1148.5, 18.13}, {1172.0, 18.0}
        };
        std::vector<double> zs = {z0, zTaperEnd - gap};
        for (const auto& b : bore) if (b[0] > z0 && b[0] < zTaperEnd - gap) zs.push_back(b[0]);
        for (const auto& o : outer) if (o[0] > z0 && o[0] < zTaperEnd - gap) zs.push_back(o[0]);
        std::sort(zs.begin(), zs.end());
        zs.erase(std::unique(zs.begin(), zs.end()), zs.end());
        std::vector<std::array<double, 4>> rings;
        for (double z : zs) {
          std::array<double, 3> b = bore.back();
          for (size_t k = 0; k + 1 < bore.size(); ++k)
            if (z >= bore[k][0] && z <= bore[k + 1][0]) {
              const double f = (bore[k + 1][0] > bore[k][0]) ? (z - bore[k][0]) / (bore[k + 1][0] - bore[k][0]) : 0.0;
              b = {z, bore[k][1] + f* (bore[k + 1][1] - bore[k][1]), bore[k][2] + f* (bore[k + 1][2] - bore[k][2])};
              break;
            }
          double R = outer.back()[1];
          for (size_t k = 0; k + 1 < outer.size(); ++k)
            if (z >= outer[k][0] && z <= outer[k + 1][0]) {
              R = outer[k][1] + (outer[k + 1][1] - outer[k][1]) * (z - outer[k][0]) / (outer[k + 1][0] - outer[k][0]);
              break;
            }
          if (b[1] + skin >= R - gap
              || b[2] + skin >= R - gap) B2FATAL("LER_QC1_BACK_SKIN " << skin << " mm leaves no room at |z|=" << z << " mm");
          rings.push_back({z, b[1] + skin, b[2] + skin, R - gap});
        }
        if (side < 0) {
          std::reverse(rings.begin(), rings.end());
          for (auto& r : rings) r[0] = -r[0];
        }
        auto* backing = makeBackingSolid("geo_elp_" + name + "_back", rings);
        auto* logi = new G4LogicalVolume(backing, Materials::get(bmEnv && *bmEnv ? bmEnv : "W"), "logi_geo_elp_" + name + "_back");
        new G4PVPlacement(0, G4ThreeVector(0, 0, 0), logi, "phys_geo_elp_" + name + "_back", sleeve, false, 0);
        B2WARNING("GeoCryostatCreator: " << name << " steel skin " << skin << " mm + " << logi->GetMaterial()->GetName()
                  << " backing behind the QC1 bore, |z| = " << z0 << " - " << zTaperEnd << " mm");
      }

      const char* linerEnv = std::getenv("LER_QC1_W_LINER");
      const double tLiner = linerEnv ? atof(linerEnv) : 0.0;
      if (tLiner > 0.0 && !hStep) {
        const char* regEnv = std::getenv("LER_QC1_W_REGION");
        const std::string region = regEnv ? regEnv : "taper";
        const char* linMatEnv = std::getenv("LER_QC1_W_MAT");
        G4Material* linerMat = Materials::get(linMatEnv && *linMatEnv ? linMatEnv : "W");
        std::vector<std::array<double, 3>> rings;
        if (region == "taper") rings = {ring(zFlatEnd, hF, vF), ring(zTaperEnd, 15.0, 15.0)};
        else if (region == "flat") rings = {ring(642.0, hF, vF), ring(zFlatEnd, hF, vF)};
        else if (region == "all") rings = {ring(642.0, hF, vF), ring(zFlatEnd, hF, vF), ring(zTaperEnd, 15.0, 15.0)};
        else if (region == "iptaper") rings = {ring(334.26, 8.0, 8.0), ring(642.0, hF, vF)};
        else B2FATAL("LER_QC1_W_REGION must be taper|flat|all|iptaper, got " << region);
        if (side < 0) std::reverse(rings.begin(), rings.end());
        auto* shell = makeEllipticalShell("geo_elp_" + name + "_wliner", rings, tLiner);
        auto* logi = new G4LogicalVolume(shell, linerMat, "logi_geo_elp_" + name + "_wliner");
        new G4PVPlacement(0, G4ThreeVector(0, 0, 0), logi, "phys_geo_elp_" + name + "_wliner", sleeve, false, 0);
        B2WARNING("GeoCryostatCreator: " << name << " bore lined with " << tLiner << " mm of "
                  << logi->GetMaterial()->GetName() << " over region '" << region << "'");
      }
    }

    //-----------------------------------------------------------------
    //                 Register the Creator
    //-----------------------------------------------------------------

    geometry::CreatorFactory<GeoCryostatCreator> GeoCryostatFactory("CryostatCreator");

    static void placeHERSleeveBore(const std::string& name, G4LogicalVolume* sleeve, int side)
    {
      if (!sleeve || sleeve->GetSolid()->Inside(G4ThreeVector(0, 0, side * 800.0)) != kInside) return;
      G4Material* vac = Materials::get("Vacuum");
      const double hF = 10.5, vF = 15.5, zTip = 380.0, rTip = 8.5, zFlat0 = 642.0, zHFlatEnd = 1022.0, zVFlatEnd = 1082.0,
                   zTaperEnd = 1172.0;
      auto ring = [&](double z, double H, double V) { return std::array<double, 3> {side * z, H, V}; };
      std::vector<std::array<double, 3>> tip = {ring(zTip, rTip, rTip), ring(zFlat0, hF, vF)};
      std::vector<std::array<double, 3>> out = {ring(zHFlatEnd, hF, vF),
                                                ring(zVFlatEnd, hF + (15.0 - hF) * (zVFlatEnd - zHFlatEnd) / (zTaperEnd - zHFlatEnd), vF),
                                                ring(zTaperEnd, 15.0, 15.0)
                                               };
      if (side < 0) {
        std::reverse(tip.begin(), tip.end());
        std::reverse(out.begin(), out.end());
      }
      std::vector<std::pair<G4VSolid*, double>> parts = {
        {makeEllipticalLoft("geo_elp_" + name + "_ipTaper", tip, 120), 0.0},
        {new G4EllipticalTube("geo_elp_" + name + "_flat", hF, vF, (zHFlatEnd - zFlat0) / 2.), side* (zHFlatEnd + zFlat0) / 2.},
        {makeEllipticalLoft("geo_elp_" + name + "_outTaper", out, 120), 0.0}
      };
      for (const auto& [solid, zc] : parts) {
        auto* logi = new G4LogicalVolume(solid, vac, "logi_" + solid->GetName());
        new G4PVPlacement(0, G4ThreeVector(0, 0, zc), logi, "phys_" + solid->GetName(), sleeve, false, 0);
      }
    }

    //-----------------------------------------------------------------
    //                 Implementation
    //-----------------------------------------------------------------

    GeoCryostatCreator::GeoCryostatCreator()
    {
      m_sensitive = new SensitiveDetector();
    }

    GeoCryostatCreator::~GeoCryostatCreator()
    {
      delete m_sensitive;
    }

    void GeoCryostatCreator::createGeometry(G4LogicalVolume& topVolume, GeometryTypes)
    {

      //######  R side index  ######
      //
      // Note that the descriptions are informational only, and
      // the description in the XML data file is authoritative.
      //
      // +- A1spc1  Right HER Beam pipe space 1
      //    +- A2wal1  Right HER Beam pipe
      //    +- A3wal1  Vacuum vessel
      //    +- A3wal2  Vacuum vessel
      //    +- A4mag1  Magnet 1 (Leak field cancel coils)
      //    +- A4mag2p1  Magnet 2 part 1 (QC1RE)
      //    +- A4mag2p2  Magnet 2 part 2 iron yoke (QC1RE)
      //    +- A4mag2p3  Magnet 2 part 3 (QC1RE)
      //    +- A4mag2p4  Magnet 2 part 4 (QC1RE)
      //    +- A4mag3p1  Magnet 3 part 1 (b3 corrector)
      //    +- A4mag3p2  Magnet 3 part 2 (b3 corrector)
      //    +- A4mag4p1  Magnet 4 part 1 (QC2RE)
      //    +- A4mag4p2  Magnet 4 part 2 (QC2RE)
      //    +- A4mag4p3  Magnet 4 part 3 (QC2RE)
      //    +- A4mag4p4  Magnet 4 part 4 (QC2RE)
      //    +- A4mag4p5  Magnet 4 part 5 (QC2RE)
      //    +- A4mag4p6  Magnet 4 part 6 (QC2RE)
      //    +- A4mag4p7  Magnet 4 part 7 (QC2RE)
      //    +- A4mag4p8  Magnet 4 part 8 (QC2RE)
      //    +- A4mag4p9  Magnet 4 part 9 (QC2RE)
      // +- A1spc2  Right HER Beam pipe space 2
      //
      // +- B1spc1  Right LER Beam pipe space 1
      //    +- B2wal1  Right LER Beam pipe
      //    +- B3wal1  Vacuum vessel
      //    +- B3wal2  Vacuum vessel
      //    +- B4mag1p1  Magnet 1 part 1 (QC1RP)
      //    +- B4mag1p2  Magnet 1 part 2 (QC1RP)
      //    +- B4mag1p3  Magnet 1 part 3 (QC1RP)
      //    +- B4mag2  Magnet 2 (b3 corrector)
      //    +- B4mag3p1  Magnet 3 part 1 (QC2RP)
      //    +- B4mag3p2  Magnet 3 part 2 (QC2RP)
      //    +- B4mag3p3  Magnet 3 part 3 (QC2RP)
      //    +- B4mag3p4  Magnet 3 part 4 (QC2RP)
      //    +- B4mag3p5  Magnet 3 part 5 (QC2RP)
      //    +- B4mag3p6  Magnet 3 part 6 (QC2RP)
      //    +- B4mag4p1  Magnet 4 part 1
      //    +- B4mag4p7  Magnet 4 part 7
      //    +- B4mag4p8  Magnet 4 part 8
      //    +- B4mag4p9  Magnet 4 part 9
      // +- B1spc2  Right LER Beam pipe space 2
      //
      // +- C1wal1 Vacuum vessel
      //    +- C2spc1 Vacuum space
      //       +- C3wal1 Cold shield
      //          +- C4spc1 Vacuum space
      //             +- C5wal1 Helium vessel
      //                +- C6spc1 Liquid helium
      //                   +- C7lyr1 Tungsten shield 1
      //                   +- C7lyr2 Epoxy
      //                   +- C7lyr3 NbTi
      //                   +- C7lyr4 Support structure
      //                   +- C7lyr5 Tungsten shield 2
      //    +- C2spc2 Vacuum space
      //       +- C3wal2 Cold shield
      //          +- C4spc2 Vacuum space
      //             +- C5wal2 Helium vessel
      //                +- C6spc2 Liquid helium
      //                   +- C7wal1 Iron yoke
      //            (+- C5wal3 disabled)
      //            (+- C5wal4 disabled)
      //      (+- C3wal3 disabled)
      //    +- C2spc3 Open space
      // +- C1wal2 Tungsten shield forward
      //
      //######  L side index  ######
      //
      // +- D1spc1  Left HER Beam pipe space
      //    +- D2wal1  Left HER Beam pipe
      //    +- D3wal1  Vacuum vessel
      //    +- D3wal2  Vacuum vessel
      //    +- D4mag1  Magnet 1 (Leak field cancel coils)
      //    +- D4mag2p1  Magnet 2 part 1 (QC1LE)
      //    +- D4mag2p2  Magnet 2 part 2 iron yoke (QC1LE)
      //    +- D4mag2p3  Magnet 2 part 3 (QC1LE)
      //    +- D4mag2p4  Magnet 2 part 4 (QC1LE)
      //    +- D4mag3p1  Magnet 3 part 1 (QC2LE)
      //    +- D4mag3p2  Magnet 3 part 2 (QC2LE)
      //    +- D4mag3p3  Magnet 3 part 3 (QC2LE)
      //    +- D4mag3p4  Magnet 3 part 4 (QC2LE)
      //    +- D4mag3p5  Magnet 3 part 5 (QC2LE)
      //    +- D4mag3p6  Magnet 3 part 6 (QC2LE)
      //
      // +- E1spc1  Left LER Beam pipe space 1
      //    +- E2wal1  Left LER Beam pipe
      //    +- E3wal1  Vacuum vessel
      //    +- E4mag1p1  Magnet 1 part 1 (QC1LP)
      //    +- E4mag1p2  Magnet 1 part 2 (QC1LP)
      //    +- E4mag1p3  Magnet 1 part 3 (QC1LP)
      //    +- E4mag2  Magnet 2 (corrector)
      //    +- E4mag3p1  Magnet 3 part 1 (QC2LP)
      //    +- E4mag3p2  Magnet 3 part 2 (QC2LP)
      //    +- E4mag3p3  Magnet 3 part 3 (QC2LP)
      //    +- E4mag3p4  Magnet 3 part 4 (QC2LP)
      //    +- E4mag3p5  Magnet 3 part 5 (QC2LP)
      //
      // +- F1wal1  Vacuum vessel
      //    +- F2spc1  Vacuum space
      //       +- F3wal1  Vacuum vessel
      //          +- F4spc1  Vacuum space
      //             +- F5wal1  Vacuum vessel
      //                +- F6spc1  Liquid helium
      //                   +- F7lyr1  Tungsten shield
      //                   +- F7lyr2  Epoxy
      //                   +- F7lyr3  NbTi
      //                   +- F7lyr4  Support structure
      //                   +- F7lyr5  Iron yoke
      //       +- F3wal2  (DISABLED in XML)
      //       +- F3wal3  (DISABLED in XML)
      //       +- F3wal4  (DISABLED in XML)
      // +- F1wal2  Tungsten shield backward

      double stepMax = 5.0 * Unit::mm;
      int flag_limitStep = int(m_config.getParameter("LimitStepLength"));

      const double unitFactor = Unit::cm / Unit::mm;

      double crossingAngleHER = m_config.getParameter("CrossingAngle.HER", 0.0415);
      double crossingAngleLER = m_config.getParameter("CrossingAngle.LER", -0.0415);

      G4Transform3D transform_HER = G4Translate3D(0., 0., 0.);
      transform_HER = transform_HER * G4RotateY3D(crossingAngleHER);

      G4Transform3D transform_LER = G4Translate3D(0., 0., 0.);
      transform_LER = transform_LER * G4RotateY3D(crossingAngleLER);

      map<string, CryostatElement> elements;
      elements["topVolume"] = {G4Transform3D::Identity, nullptr, &topVolume};

      //--------------
      //-   Bounding shapes

      // right bounding shape 1
      CryostatElement tubeR;
      std::string prep = "TubeR.";

      const int TubeR_N = int(m_config.getParameter(prep + "N"));

      std::vector<double> TubeR_Z(TubeR_N);
      std::vector<double> TubeR_R(TubeR_N);
      std::vector<double> TubeR_r(TubeR_N);

      for (int i = 0; i < TubeR_N; ++i) {
        ostringstream ossZID;
        ossZID << "Z" << i;

        ostringstream ossRID;
        ossRID << "R" << i;

        ostringstream ossrID;
        ossrID << "r" << i;

        TubeR_Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
        TubeR_R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
        TubeR_r[i] = m_config.getParameter(prep + ossrID.str(), 0.0) * unitFactor;
      }

      tubeR.transform = G4Translate3D(0., 0., 0.);
      tubeR.geo = new G4Polycone("geo_TubeR_name", 0, 2 * M_PI, TubeR_N, &(TubeR_Z[0]), &(TubeR_r[0]), &(TubeR_R[0]));
      tubeR.logi = NULL;
      elements["TubeR"] = tubeR;

      // right bounding shape 2
      CryostatElement tubeR2;
      prep = "TubeR2.";
      const int TubeR2_N = int(m_config.getParameter(prep + "N"));

      std::vector<double> TubeR2_Z(TubeR2_N);
      std::vector<double> TubeR2_R(TubeR2_N);
      std::vector<double> TubeR2_r(TubeR2_N);

      for (int i = 0; i < TubeR2_N; ++i) {
        ostringstream ossZID;
        ossZID << "Z" << i;

        ostringstream ossRID;
        ossRID << "R" << i;

        ostringstream ossrID;
        ossrID << "r" << i;

        TubeR2_Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
        TubeR2_R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
        TubeR2_r[i] =  m_config.getParameter(prep + ossrID.str(), 0.0) * unitFactor;
      }

      tubeR2.transform = G4Translate3D(0., 0., 0.);
      tubeR2.geo = new G4Polycone("geo_TubeR2_name", 0, 2 * M_PI, TubeR2_N, &(TubeR2_Z[0]), &(TubeR2_r[0]), &(TubeR2_R[0]));
      tubeR2.logi = NULL;
      elements["TubeR2"] = tubeR2;

      // left bounding shape
      CryostatElement tubeL;
      prep = "TubeL.";
      const int TubeL_N = int(m_config.getParameter(prep + "N"));

      std::vector<double> TubeL_Z(TubeL_N);
      std::vector<double> TubeL_R(TubeL_N);
      std::vector<double> TubeL_r(TubeL_N);

      for (int i = 0; i < TubeL_N; ++i) {
        ostringstream ossZID;
        ossZID << "Z" << i;

        ostringstream ossRID;
        ossRID << "R" << i;

        ostringstream ossrID;
        ossrID << "r" << i;

        TubeL_Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
        TubeL_R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
        TubeL_r[i] = m_config.getParameter(prep + ossrID.str()) * unitFactor;
      }

      tubeL.transform = G4Translate3D(0., 0., 0.);
      tubeL.geo = new G4Polycone("geo_TubeL_name", 0, 2 * M_PI, TubeL_N, &(TubeL_Z[0]), &(TubeL_r[0]), &(TubeL_R[0]));
      tubeL.logi = NULL;
      elements["TubeL"] = tubeL;

      //--------------
      // Special cases with complex geometry

      //--------------
      //-   A1spc1 and B1spc1

      // space containing all structures around right HER beam pipe, part 1
      CryostatElement A1spc1;
      prep = "A1spc1.";
      const int A1spc1_N = int(m_config.getParameter(prep + "N"));

      std::vector<double> A1spc1_Z(A1spc1_N);
      std::vector<double> A1spc1_r(A1spc1_N);
      std::vector<double> A1spc1_R(A1spc1_N);

      for (int i = 0; i < A1spc1_N; ++i) {
        ostringstream ossZID;
        ossZID << "Z" << i;

        ostringstream ossRID;
        ossRID << "R" << i;

        ostringstream ossrID;
        ossrID << "r" << i;

        A1spc1_Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
        A1spc1_R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
        A1spc1_r[i] =  m_config.getParameter(prep + ossrID.str(), 0.0) * unitFactor;
      }

      A1spc1.transform = transform_HER;
      G4Polycone* geo_A1spc1xx = new G4Polycone("geo_A1spc1xx_name", 0, 2 * M_PI, A1spc1_N, &(A1spc1_Z[0]), &(A1spc1_r[0]),
                                                &(A1spc1_R[0]));

      // space containing all structures around right HER beam pipe, part 2
      CryostatElement A1spc2;
      prep  = "A1spc2.";
      const int A1spc2_N = int(m_config.getParameter(prep + "N"));

      std::vector<double> A1spc2_Z(A1spc2_N);
      std::vector<double> A1spc2_R(A1spc2_N);
      std::vector<double> A1spc2_r(A1spc2_N);

      for (int i = 0; i < A1spc2_N; ++i) {
        ostringstream ossZID;
        ossZID << "Z" << i;

        ostringstream ossRID;
        ossRID << "R" << i;

        ostringstream ossrID;
        ossrID << "r" << i;

        A1spc2_Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
        A1spc2_R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
        A1spc2_r[i] =  m_config.getParameter(prep + ossrID.str(), 0.0) * unitFactor;
      }

      A1spc2.transform = transform_HER;
      G4Polycone* geo_A1spc2xx = new G4Polycone("geo_A1spc2xx_name", 0, 2 * M_PI, A1spc2_N, &(A1spc2_Z[0]), &(A1spc2_r[0]),
                                                &(A1spc2_R[0]));

      // space containing all structures around right LER beam pipe, part 1
      CryostatElement B1spc1;
      prep = "B1spc1.";
      const int B1spc1_N = int(m_config.getParameter(prep + "N"));

      std::vector<double> B1spc1_Z(B1spc1_N);
      std::vector<double> B1spc1_R(B1spc1_N);
      std::vector<double> B1spc1_r(B1spc1_N);

      for (int i = 0; i < B1spc1_N; ++i) {
        ostringstream ossZID;
        ossZID << "Z" << i;

        ostringstream ossRID;
        ossRID << "R" << i;

        ostringstream ossrID;
        ossrID << "r" << i;

        B1spc1_Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
        B1spc1_R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
        B1spc1_r[i] =  m_config.getParameter(prep + ossrID.str(), 0.0) * unitFactor;
      }

      B1spc1.transform = transform_LER;
      G4Polycone* geo_B1spc1xx = new G4Polycone("geo_B1spc1xx_name", 0, 2 * M_PI, B1spc1_N, &(B1spc1_Z[0]), &(B1spc1_r[0]),
                                                &(B1spc1_R[0]));

      // space containing all structures around right LER beam pipe, part 2
      CryostatElement B1spc2;
      prep = "B1spc2.";
      const int B1spc2_N = int(m_config.getParameter(prep + "N"));

      std::vector<double> B1spc2_Z(B1spc2_N);
      std::vector<double> B1spc2_R(B1spc2_N);
      std::vector<double> B1spc2_r(B1spc2_N);

      for (int i = 0; i < B1spc2_N; ++i) {
        ostringstream ossZID;
        ossZID << "Z" << i;

        ostringstream ossRID;
        ossRID << "R" << i;

        ostringstream ossrID;
        ossrID << "r" << i;

        B1spc2_Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
        B1spc2_R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
        B1spc2_r[i] =  m_config.getParameter(prep + ossrID.str(), 0.0) * unitFactor;
      }

      B1spc2.transform = transform_LER;
      G4Polycone* geo_B1spc2xx = new G4Polycone("geo_B1spc2xx_name", 0, 2 * M_PI, B1spc2_N, &(B1spc2_Z[0]), &(B1spc2_r[0]),
                                                &(B1spc2_R[0]));

      // final cut
      B1spc2.geo = new G4IntersectionSolid("geo_B1spc2_name", geo_B1spc2xx, elements["TubeR2"].geo, B1spc2.transform.inverse());
      B1spc2.logi = NULL;

      G4IntersectionSolid* geo_B1spc1x = new G4IntersectionSolid("geo_B1spc1x_name", geo_B1spc1xx, elements["TubeR"].geo,
                                                                 B1spc1.transform.inverse());
      G4UnionSolid* geo_B1spc1_raw = new G4UnionSolid("geo_B1spc1_raw_name", geo_B1spc1x, B1spc2.geo);

      A1spc2.geo = new G4IntersectionSolid("geo_A1spc2_name", geo_A1spc2xx, elements["TubeR2"].geo, A1spc2.transform.inverse());
      A1spc2.logi = NULL;

      G4IntersectionSolid* geo_A1spc1xy = new G4IntersectionSolid("geo_A1spc1xy_name", geo_A1spc1xx, elements["TubeR"].geo,
                                                                  A1spc1.transform.inverse());
      G4UnionSolid* geo_A1spc1_raw = new G4UnionSolid("geo_A1spc1_raw_name", geo_A1spc1xy, A1spc2.geo);

      // A1spc1 (HER) excludes B1spc1's raw volume
      G4VSolid* geo_LER_protect = new G4Tubs("geo_LER_protect", 0.0, 1.32 * unitFactor, 2500.0, 0.0, 2 * M_PI);
      G4VSolid* geo_A1spc1_clipped = new G4SubtractionSolid("geo_A1spc1_clipped", geo_A1spc1_raw, geo_LER_protect,
                                                            A1spc1.transform.inverse() * B1spc1.transform);
      geo_A1spc1_clipped = clipAgainstBeamPipeShields(geo_A1spc1_clipped, A1spc1.transform,
      {"phys_Lv1TaHERDwn_name", "phys_Lv1SUSHERDwn_name", "phys_Lv1TaHERUp_name", "phys_Lv1SUSHERUp_name", "phys_CuFlangeFwd_name", "phys_AdditionalShield_FWD"});
      A1spc1.geo = geo_A1spc1_clipped;
      G4VSolid* geo_B1spc1_clipped = new G4SubtractionSolid("geo_B1spc1_name", geo_B1spc1_raw, geo_A1spc1_clipped,
                                                            B1spc1.transform.inverse() * A1spc1.transform);
      geo_B1spc1_clipped = clipAgainstBeamPipeShields(geo_B1spc1_clipped, B1spc1.transform,
      {"phys_Lv1TaLERUp_name", "phys_Lv1SUSLERUp_name", "phys_Lv1TaLERDwn_name", "phys_Lv1SUSLERDwn_name", "phys_CuFlangeFwd_name", "phys_AdditionalShield_FWD"});
      B1spc1.geo = geo_B1spc1_clipped;

      CryostatElement A1spc1_raw;
      A1spc1_raw.geo = geo_A1spc1_raw;
      A1spc1_raw.transform = A1spc1.transform;
      A1spc1_raw.logi = NULL;
      elements["A1spc1_raw"] = A1spc1_raw;

      CryostatElement B1spc1_raw;
      B1spc1_raw.geo = geo_B1spc1_raw;
      B1spc1_raw.transform = B1spc1.transform;
      B1spc1_raw.logi = NULL;
      elements["B1spc1_raw"] = B1spc1_raw;

      string strMat_A1spc1 = m_config.getParameterStr("A1spc1.Material");
      G4Material* mat_A1spc1 = Materials::get(strMat_A1spc1);
      A1spc1.logi =  new G4LogicalVolume(A1spc1.geo, mat_A1spc1, "logi_A1spc1_name");
      if (flag_limitStep)
        A1spc1.logi->SetUserLimits(new G4UserLimits(stepMax));

      //put volume
      setColor(*A1spc1.logi, "#CC0000");
      //setVisibility(*A1spc1.logi, false);
      new G4PVPlacement(A1spc1.transform, A1spc1.logi, "phys_A1spc1_name", &topVolume, false, 0);

      string strMat_B1spc1 = m_config.getParameterStr("B1spc1.Material");
      G4Material* mat_B1spc1 = Materials::get(strMat_B1spc1);
      B1spc1.logi =  new G4LogicalVolume(B1spc1.geo, mat_B1spc1, "logi_B1spc1_name");
      if (flag_limitStep)
        B1spc1.logi->SetUserLimits(new G4UserLimits(stepMax));

      //put volume
      setColor(*B1spc1.logi, "#CC0000");
      //setVisibility(*B1spc1.logi, false);
      new G4PVPlacement(B1spc1.transform, B1spc1.logi, "phys_B1spc1_name", &topVolume, false, 0);

      elements["A1spc1"] = A1spc1;
      elements["A1spc2"] = A1spc2;
      elements["B1spc1"] = B1spc1;
      elements["B1spc2"] = B1spc2;

      //--------------
      //-   C1wal1

      //get parameters from .xml file
      CryostatElement C1wal1;
      prep =  "C1wal1.";
      const int C1wal1_N = m_config.getParameter(prep + "N");

      std::vector<double> C1wal1_Z(C1wal1_N);
      std::vector<double> C1wal1_R(C1wal1_N);
      std::vector<double> C1wal1_r(C1wal1_N);

      for (int i = 0; i < C1wal1_N; ++i) {
        ostringstream ossZID;
        ossZID << "Z" << i;

        ostringstream ossRID;
        ossRID << "R" << i;

        ostringstream ossrID;
        ossrID << "r" << i;

        C1wal1_Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
        C1wal1_R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
        C1wal1_r[i] =  m_config.getParameter(prep + ossrID.str(), 0.0) * unitFactor;
      }

      C1wal1.transform = G4Translate3D(0., 0., 0.);

      //define geometry
      G4Polycone* geo_C1wal1xxx = new G4Polycone("geo_C1wal1xxx_name", 0, 2 * M_PI, C1wal1_N, &(C1wal1_Z[0]), &(C1wal1_r[0]),
                                                 &(C1wal1_R[0]));
      G4IntersectionSolid* geo_C1wal1xx = new G4IntersectionSolid("geo_C1wal1xx_name", geo_C1wal1xxx, elements["TubeR"].geo,
                                                                  elements["TubeR"].transform);
      G4SubtractionSolid* geo_C1wal1x = new G4SubtractionSolid("geo_C1wal1x_name", geo_C1wal1xx, elements["A1spc1"].geo,
                                                               elements["A1spc1"].transform);
      C1wal1.geo = new G4SubtractionSolid("geo_C1wal1_name", geo_C1wal1x, elements["B1spc1"].geo, elements["B1spc1"].transform);
      C1wal1.geo = clipAgainstBeamPipeShields(C1wal1.geo, C1wal1.transform,
      {"phys_CuFlangeFwd_name", "phys_Lv1TaLERUp_name", "phys_Lv1SUSLERUp_name", "phys_Lv1TaHERDwn_name", "phys_Lv1SUSHERDwn_name", "phys_AdditionalShield_FWD"});

      string strMat_C1wal1 = m_config.getParameterStr(prep + "Material");
      G4Material* mat_C1wal1 = Materials::get(strMat_C1wal1);
      C1wal1.logi =  new G4LogicalVolume(C1wal1.geo, mat_C1wal1, "logi_C1wal1_name");

      //put volume
      setColor(*C1wal1.logi, "#CC0000");
      setVisibility(*C1wal1.logi, false);
      new G4PVPlacement(0, G4ThreeVector(0, 0, 0), C1wal1.logi, "phys_C1wal1_name", &topVolume, false, 0);

      elements["C1wal1"] = C1wal1;

      //--------------
      //-   D1spc1 and E1spc1

      // space containing all structures around left HER beam pipe
      CryostatElement D1spc1;
      prep = "D1spc1.";
      const int D1spc1_N = m_config.getParameter(prep + "N");

      std::vector<double> D1spc1_Z(D1spc1_N);
      std::vector<double> D1spc1_r(D1spc1_N);
      std::vector<double> D1spc1_R(D1spc1_N);

      for (int i = 0; i < D1spc1_N; ++i) {
        ostringstream ossZID;
        ossZID << "Z" << i;

        ostringstream ossRID;
        ossRID << "R" << i;

        ostringstream ossrID;
        ossrID << "r" << i;

        D1spc1_Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
        D1spc1_R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
        D1spc1_r[i] =  m_config.getParameter(prep + ossrID.str(), 0.0) * unitFactor;
      }

      D1spc1.transform = transform_HER;
      G4Polycone* geo_D1spc1xx = new G4Polycone("geo_D1spc1xx_name", 0, 2 * M_PI, D1spc1_N, &(D1spc1_Z[0]), &(D1spc1_r[0]),
                                                &(D1spc1_R[0]));

      // space containing all structures around left LER beam pipe
      CryostatElement E1spc1;
      prep = "E1spc1.";
      const int E1spc1_N = int(m_config.getParameter(prep + "N"));

      std::vector<double> E1spc1_Z(E1spc1_N);
      std::vector<double> E1spc1_R(E1spc1_N);
      std::vector<double> E1spc1_r(E1spc1_N);

      for (int i = 0; i < E1spc1_N; ++i) {
        ostringstream ossZID;
        ossZID << "Z" << i;

        ostringstream ossRID;
        ossRID << "R" << i;

        ostringstream ossrID;
        ossrID << "r" << i;

        E1spc1_Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
        E1spc1_R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
        E1spc1_r[i] =  m_config.getParameter(prep + ossrID.str(), 0.0) * unitFactor;
      }

      E1spc1.transform = transform_LER;
      G4Polycone* geo_E1spc1xx = new G4Polycone("geo_E1spc1xx_name", 0, 2 * M_PI, E1spc1_N, &(E1spc1_Z[0]), &(E1spc1_r[0]),
                                                &(E1spc1_R[0]));

      // final cut
      G4IntersectionSolid* geo_D1spc1_raw = new G4IntersectionSolid("geo_D1spc1_raw_name", geo_D1spc1xx, elements["TubeL"].geo,
          D1spc1.transform.inverse());
      G4IntersectionSolid* geo_E1spc1_raw = new G4IntersectionSolid("geo_E1spc1_raw_name", geo_E1spc1xx, elements["TubeL"].geo,
          E1spc1.transform.inverse());

      // D1spc1 (HER) excludes E1spc1's raw volume, as originally (one
      // directional by design, mirroring A1spc1/B1spc1 above - see that
      // comment). D1spc1_raw is also registered as its own named element
      // so E2Ta's Ta sleeve can Subtract(D1spc1_raw) directly instead of
      // going through the (unclipped) E1spc1.
      G4VSolid* geo_LER_protect_back = new G4Tubs("geo_LER_protect_back", 0.0, 1.32 * unitFactor, 2500.0, 0.0, 2 * M_PI);
      G4VSolid* geo_D1spc1_clipped = new G4SubtractionSolid("geo_D1spc1_clipped", geo_D1spc1_raw, geo_LER_protect_back,
                                                            D1spc1.transform.inverse() * E1spc1.transform);
      geo_D1spc1_clipped = clipAgainstBeamPipeShields(geo_D1spc1_clipped, D1spc1.transform,
      {"phys_Lv1TaHERUp_name", "phys_Lv1SUSHERUp_name", "phys_Lv1TaHERDwn_name", "phys_Lv1SUSHERDwn_name", "phys_CuFlangeBwd_name", "phys_AdditionalShield_BWD"});
      D1spc1.geo = geo_D1spc1_clipped;
      G4VSolid* geo_E1spc1_clipped = new G4SubtractionSolid("geo_E1spc1_name", geo_E1spc1_raw, geo_D1spc1_clipped,
                                                            E1spc1.transform.inverse() * D1spc1.transform);
      geo_E1spc1_clipped = clipAgainstBeamPipeShields(geo_E1spc1_clipped, E1spc1.transform,
      {"phys_Lv1TaLERDwn_name", "phys_Lv1SUSLERDwn_name", "phys_Lv1TaLERUp_name", "phys_Lv1SUSLERUp_name", "phys_CuFlangeBwd_name", "phys_AdditionalShield_BWD"});
      E1spc1.geo = geo_E1spc1_clipped;

      CryostatElement D1spc1_raw;
      D1spc1_raw.geo = geo_D1spc1_raw;
      D1spc1_raw.transform = D1spc1.transform;
      D1spc1_raw.logi = NULL;
      elements["D1spc1_raw"] = D1spc1_raw;

      CryostatElement E1spc1_raw;
      E1spc1_raw.geo = geo_E1spc1_raw;
      E1spc1_raw.transform = E1spc1.transform;
      E1spc1_raw.logi = NULL;
      elements["E1spc1_raw"] = E1spc1_raw;

      string strMat_D1spc1 = m_config.getParameterStr("D1spc1.Material");
      G4Material* mat_D1spc1 = Materials::get(strMat_D1spc1);
      D1spc1.logi =  new G4LogicalVolume(D1spc1.geo, mat_D1spc1, "logi_D1spc1_name");
      if (flag_limitStep)
        D1spc1.logi->SetUserLimits(new G4UserLimits(stepMax));

      //put volume
      setColor(*D1spc1.logi, "#CC0000");
      //setVisibility(*D1spc1.logi, false);
      new G4PVPlacement(D1spc1.transform, D1spc1.logi, "phys_D1spc1_name", &topVolume, false, 0);

      string strMat_E1spc1 = m_config.getParameterStr(prep + "Material");
      G4Material* mat_E1spc1 = Materials::get(strMat_E1spc1);
      E1spc1.logi =  new G4LogicalVolume(E1spc1.geo, mat_E1spc1, "logi_E1spc1_name");
      if (flag_limitStep)
        E1spc1.logi->SetUserLimits(new G4UserLimits(stepMax));

      //put volume
      setColor(*E1spc1.logi, "#CC0000");
      //setVisibility(*E1spc1.logi, false);
      new G4PVPlacement(E1spc1.transform, E1spc1.logi, "phys_E1spc1_name", &topVolume, false, 0);

      elements["E1spc1"] = E1spc1;
      elements["D1spc1"] = D1spc1;


      //--------------
      //-   F1wal1

      //get parameters from .xml file
      CryostatElement F1wal1;
      prep = "F1wal1.";
      const int F1wal1_N = int(m_config.getParameter(prep + "N"));

      std::vector<double> F1wal1_Z(F1wal1_N);
      std::vector<double> F1wal1_R(F1wal1_N);
      std::vector<double> F1wal1_r(F1wal1_N);

      for (int i = 0; i < F1wal1_N; ++i) {
        ostringstream ossZID;
        ossZID << "Z" << i;

        ostringstream ossRID;
        ossRID << "R" << i;

        ostringstream ossrID;
        ossrID << "r" << i;

        F1wal1_Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
        F1wal1_R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
        F1wal1_r[i] =  m_config.getParameter(prep + ossrID.str(), 0.0) * unitFactor;
      }

      F1wal1.transform = G4Translate3D(0., 0., 0.);

      //define geometry
      G4Polycone* geo_F1wal1xxx = new G4Polycone("geo_F1wal1xxx_name", 0, 2 * M_PI, F1wal1_N, &(F1wal1_Z[0]), &(F1wal1_r[0]),
                                                 &(F1wal1_R[0]));
      G4IntersectionSolid* geo_F1wal1xx = new G4IntersectionSolid("geo_F1wal1xx_name", geo_F1wal1xxx, elements["TubeL"].geo,
                                                                  elements["TubeL"].transform);
      G4SubtractionSolid* geo_F1wal1x = new G4SubtractionSolid("geo_F1wal1x_name", geo_F1wal1xx, elements["D1spc1"].geo,
                                                               elements["D1spc1"].transform);
      F1wal1.geo = new G4SubtractionSolid("geo_F1wal1_name", geo_F1wal1x, elements["E1spc1"].geo, elements["E1spc1"].transform);
      F1wal1.geo = clipAgainstBeamPipeShields(F1wal1.geo, F1wal1.transform,
      {"phys_CuFlangeBwd_name", "phys_Lv1TaLERDwn_name", "phys_Lv1SUSLERDwn_name", "phys_Lv1TaHERUp_name", "phys_Lv1SUSHERUp_name", "phys_AdditionalShield_BWD"});

      string strMat_F1wal1 = m_config.getParameterStr(prep + "Material");
      G4Material* mat_F1wal1 = Materials::get(strMat_F1wal1);
      F1wal1.logi =  new G4LogicalVolume(F1wal1.geo, mat_F1wal1, "logi_F1wal1_name");

      //put volume
      setColor(*F1wal1.logi, "#CC0000");
      setVisibility(*F1wal1.logi, false);
      new G4PVPlacement(F1wal1.transform, F1wal1.logi, "phys_F1wal1_name", &topVolume, false, 0);

      elements["F1wal1"] = F1wal1;


      //--------------
      //-   Cryostats' supports

      std::vector<std::string> supports;
      boost::split(supports, m_config.getParameterStr("Support"), boost::is_any_of(" "));
      for (const auto& name : supports) {
        // storable element
        CryostatElement sup;
        prep = name + ".";

        double box_W = m_config.getParameter(prep + "W") * unitFactor;
        double box_H = m_config.getParameter(prep + "H") * unitFactor;
        double box_L = m_config.getParameter(prep + "L") * unitFactor;
        double box_X0 = m_config.getParameter(prep + "X0") * unitFactor;
        double box_Y0 = m_config.getParameter(prep + "Y0") * unitFactor;
        double box_Z0 = m_config.getParameter(prep + "Z0") * unitFactor;

        double trd_W1 = m_config.getParameter(prep + "trdW1") * unitFactor;
        double trd_W2 = m_config.getParameter(prep + "trdW2") * unitFactor;
        double trd_L = m_config.getParameter(prep + "trdL") * unitFactor;
        double trd_H = m_config.getParameter(prep + "trdH") * unitFactor;
        double trd_X0 = m_config.getParameter(prep + "trdX0") * unitFactor;
        double trd_Y0 = m_config.getParameter(prep + "trdY0") * unitFactor;
        double trd_Z0 = m_config.getParameter(prep + "trdZ0") * unitFactor;

        double sup_PHI = m_config.getParameter(prep + "PHI");

        int sup_cut_N = int(m_config.getParameter(prep + "N", 0));

        // transformations
        G4Transform3D transform_box = G4Translate3D(box_X0, box_Y0, box_Z0);
        transform_box = transform_box * G4RotateY3D(sup_PHI / Unit::rad);

        G4Transform3D transform_trd = G4Translate3D(trd_X0, trd_Y0, trd_Z0);
        transform_trd = transform_trd * G4RotateY3D(sup_PHI / Unit::rad) * G4RotateX3D(M_PI / 2.0 / Unit::rad);

        //define geometry
        string geo_box_name = "geo_" + name + "_box_name";
        string geo_trd_name = "geo_" + name + "_trd_name";

        string geo_sup_name;
        if (sup_cut_N == 0) {
          geo_sup_name = "geo_" + name + "_name";
        } else {
          geo_sup_name = "geo_" + name + "_x_name";
        }

        G4Box* geo_box = new G4Box(geo_box_name, box_W / 2.0, box_H / 2.0, box_L / 2.0);
        G4Trd* geo_trd = new G4Trd(geo_trd_name, trd_W1 / 2.0, trd_W2 / 2.0, trd_L / 2.0, trd_L / 2.0, trd_H / 2.0);

        G4VSolid* geo_sup = new G4UnionSolid(geo_sup_name, geo_box, geo_trd, transform_box.inverse() * transform_trd);

        // cuts
        for (int i = 0; i < sup_cut_N; ++i) {
          ostringstream oss_block_num;
          oss_block_num << i;

          double cut_type = m_config.getParameter(prep + "cutType" + oss_block_num.str());
          string geo_supx_name;
          if (i == sup_cut_N - 1) {
            geo_supx_name = "geo_" + name + "_name";
          } else {
            geo_sup_name = "geo_" + name + "_x" + oss_block_num.str() + "_name";
          }
          string geo_cut_name = "geo_" + name + "_cut" + oss_block_num.str() + "_name";

          G4VSolid* geo_cut;
          //if(cut_type == "Box")
          if (cut_type == 0.0) {
            double cut_L = m_config.getParameter(prep + "cutL" + oss_block_num.str()) * unitFactor;
            double cut_W = m_config.getParameter(prep + "cutW" + oss_block_num.str()) * unitFactor;
            double cut_H = m_config.getParameter(prep + "cutH" + oss_block_num.str()) * unitFactor;

            geo_cut = new G4Box(geo_cut_name, cut_W / 2.0, cut_H / 2.0, cut_L / 2.0);
            // else if(cut_type == "Tubs")
          } else { // if (cut_type != 0.0) {
            double cut_L = m_config.getParameter(prep + "cutL" + oss_block_num.str()) * unitFactor;
            double cut_R = m_config.getParameter(prep + "cutR" + oss_block_num.str()) * unitFactor;

            geo_cut = new G4Tubs(geo_cut_name, 0.0, cut_R, cut_L / 2.0, 0.0, 2.0 * M_PI);
          }
          //} else
          //  continue;

          double cut_X0 = m_config.getParameter(prep + "cutDX" + oss_block_num.str()) * unitFactor;
          double cut_Y0 = m_config.getParameter(prep + "cutDY" + oss_block_num.str()) * unitFactor;
          double cut_Z0 = m_config.getParameter(prep + "cutDZ" + oss_block_num.str()) * unitFactor;
          double cut_PHI = m_config.getParameter(prep + "cutPHI" + oss_block_num.str(), 0.0);
          double cut_TH = m_config.getParameter(prep + "cutTH" + oss_block_num.str(), 0.0);

          G4Transform3D cut_transform = G4Translate3D(cut_X0, cut_Y0, cut_Z0);
          cut_transform = cut_transform * G4RotateX3D(cut_PHI / Unit::rad);
          cut_transform = cut_transform * G4RotateZ3D(cut_TH / Unit::rad);

          geo_sup = new G4SubtractionSolid(geo_sup_name, geo_sup, geo_cut,  cut_transform);
        }

        sup.geo = geo_sup;
        sup.transform = transform_box;

        string strMat_sup = m_config.getParameterStr(prep + "Material");
        G4Material* mat_sup = Materials::get(strMat_sup);

        string logi_sup_name = "logi_" + name + "_name";
        G4LogicalVolume* logi_sup = new G4LogicalVolume(sup.geo, mat_sup, logi_sup_name);

        sup.logi = logi_sup;

        //put volume
        setColor(*logi_sup, "#0000CC");
        //setVisibility(*logi_sup, false);
        string phys_sup_name = "phys_" + name + "_name";
        new G4PVPlacement(sup.transform, sup.logi, phys_sup_name, &topVolume, false, 0);

        elements[name] = sup;
      }


      //--------------
      //-   Rest of elements with typical geometry

      std::vector<std::string> straightSections;
      boost::split(straightSections, m_config.getParameterStr("Straight"), boost::is_any_of(" "));
      for (const auto& name : straightSections) {
        prep = name + ".";

        CryostatElement polycone;

        int N = int(m_config.getParameter(prep + "N"));

        std::vector<double> Z(N);
        std::vector<double> R(N);
        std::vector<double> r(N);

        for (int i = 0; i < N; ++i) {
          ostringstream ossZID;
          ossZID << "Z" << i;

          ostringstream ossRID;
          ossRID << "R" << i;

          ostringstream ossrID;
          ossrID << "r" << i;

          Z[i] = m_config.getParameter(prep + ossZID.str()) * unitFactor;
          R[i] = m_config.getParameter(prep + ossRID.str()) * unitFactor;
          r[i] = m_config.getParameter(prep + ossrID.str(), 0.0) * unitFactor;
        }

        polycone.transform = G4Translate3D(0.0, 0.0, 0.0);

        //define geometry
        string motherVolume = m_config.getParameterStr(prep + "MotherVolume");
        string subtractStr = m_config.getParameterStr(prep + "Subtract", "");
        std::vector<std::string> subtractNames;
        if (subtractStr != "") boost::split(subtractNames, subtractStr, boost::is_any_of(" "));
        string subtract = subtractNames.empty() ? "" : subtractNames[0];

        string intersectStr = m_config.getParameterStr(prep + "Intersect", "");
        std::vector<std::string> intersectNames;
        if (intersectStr != "") boost::split(intersectNames, intersectStr, boost::is_any_of(" "));
        string intersect = intersectNames.empty() ? "" : intersectNames[0];

        string geo_polyconexx_name = "geo_" + name + "xx_name";
        string geo_polyconex_name = "geo_" + name + "x_name";
        string geo_polycone_name = "geo_" + name + "_name";

        G4VSolid* geo_polyconexx, *geo_polycone;

        if (subtract != "" && intersect != "") {
          geo_polyconexx = new G4Polycone(geo_polyconexx_name, 0.0, 2 * M_PI, N, &(Z[0]), &(r[0]), &(R[0]));
          G4VSolid* geo_polyconex = new G4SubtractionSolid(geo_polyconex_name, geo_polyconexx, elements[subtract].geo,
                                                           elements[motherVolume].transform.inverse()*polycone.transform.inverse()*elements[subtract].transform);
          geo_polycone = new G4IntersectionSolid(geo_polycone_name, geo_polyconex, elements[intersect].geo,
                                                 elements[motherVolume].transform.inverse()*polycone.transform.inverse()*elements[intersect].transform);
        } else if (subtract != "") {
          geo_polyconexx = new G4Polycone(geo_polyconexx_name, 0.0, 2 * M_PI, N, &(Z[0]), &(r[0]), &(R[0]));
          geo_polycone = new G4SubtractionSolid(geo_polycone_name, geo_polyconexx, elements[subtract].geo,
                                                elements[motherVolume].transform.inverse()*polycone.transform.inverse()*elements[subtract].transform);
        } else if (intersect != "") {
          geo_polyconexx = new G4Polycone(geo_polyconexx_name, 0.0, 2 * M_PI, N, &(Z[0]), &(r[0]), &(R[0]));
          geo_polycone = new G4IntersectionSolid(geo_polycone_name, geo_polyconexx, elements[intersect].geo,
                                                 elements[motherVolume].transform.inverse()*polycone.transform.inverse()*elements[intersect].transform);
        } else
          geo_polycone = new G4Polycone(geo_polycone_name, 0.0, 2 * M_PI, N, &(Z[0]), &(r[0]), &(R[0]));

        for (size_t k = 1; k < subtractNames.size(); ++k) {
          const string& subtract2 = subtractNames[k];
          geo_polycone = new G4SubtractionSolid(geo_polycone_name + "_s" + std::to_string(k), geo_polycone,
                                                elements[subtract2].geo,
                                                elements[motherVolume].transform.inverse()*polycone.transform.inverse()*elements[subtract2].transform);
        }
        for (size_t k = 1; k < intersectNames.size(); ++k) {
          const string& intersect2 = intersectNames[k];
          geo_polycone = new G4IntersectionSolid(geo_polycone_name + "_i" + std::to_string(k), geo_polycone,
                                                 elements[intersect2].geo,
                                                 elements[motherVolume].transform.inverse()*polycone.transform.inverse()*elements[intersect2].transform);
        }

        bool clipMother = (m_config.getParameter(prep + "ClipMother", 1.0) != 0.0);
        if (motherVolume != "" && clipMother) {
          G4VSolid* motherGeo = nullptr;
          if (elements.find(motherVolume) != elements.end() && elements[motherVolume].geo != nullptr) {
            motherGeo = elements[motherVolume].geo;
          }
          if (motherGeo != nullptr) {
            geo_polycone = new G4IntersectionSolid(geo_polycone_name + "_clip_mother", geo_polycone, motherGeo,
                                                   polycone.transform.inverse());
          }
        }

        polycone.geo = geo_polycone;

        // define logical volume
        string strMat_polycone = m_config.getParameterStr(prep + "Material");
        if ((name == "B2Ta" || name == "E2Ta")) {
          const char* matEnv = std::getenv("LER_QC1_SLEEVE_MAT");
          if (matEnv && *matEnv) {
            strMat_polycone = matEnv;
            B2WARNING("GeoCryostatCreator: " << name << " material overridden to " << strMat_polycone);
          }
        }
        G4Material* mat_polycone = Materials::get(strMat_polycone);
        string logi_polycone_name = "logi_" + name + "_name";
        polycone.logi =  new G4LogicalVolume(polycone.geo, mat_polycone, logi_polycone_name);
        setColor(*polycone.logi, "#CC0000");
        setVisibility(*polycone.logi, false);

        //put volume
        string phys_polycone_name = "phys_" + name + "_name";
        new G4PVPlacement(polycone.transform, polycone.logi, phys_polycone_name, elements[motherVolume].logi, false, 0);

        if (name.find("TungstenShield") != string::npos) {
          int identifier = 300;
          if (name.find("IP") != string::npos) identifier = 301;
          polycone.logi->SetSensitiveDetector(new BkgSensitiveDetector("IR", identifier));
          B2INFO("Registering sensitive detector for: " << name << " with ID " << identifier);
          B2INFO("Placing " << name << " in " << motherVolume << " at Z=" << polycone.transform.getTranslation().z());
        }

        //to use it later in "intersect" and "subtract"
        polycone.transform = polycone.transform * elements[motherVolume].transform;

        elements[name] = polycone;
      }


      //--------------------------------------------------------------------------------------------
      //-   Shields

      std::vector<std::string> shields;
      boost::split(shields, m_config.getParameterStr("Shield"), boost::is_any_of(" "));
      for (const auto& name : shields) {
        prep = name + ".";

        //-   Shield made as box with optional subtracted box-shaped inner space (hole)

        double shield_W = m_config.getParameter(prep + "W") * unitFactor;
        double shield_H = m_config.getParameter(prep + "H") * unitFactor;
        double shield_L = m_config.getParameter(prep + "L") * unitFactor;
        double shield_X0 = m_config.getParameter(prep + "X0") * unitFactor;
        double shield_Y0 = m_config.getParameter(prep + "Y0") * unitFactor;
        double shield_Z0 = m_config.getParameter(prep + "Z0") * unitFactor;

        double shield_hole_W = m_config.getParameter(prep + "holeW", 0) * unitFactor;
        double shield_hole_H = m_config.getParameter(prep + "holeH", 0) * unitFactor;
        double shield_hole_L = m_config.getParameter(prep + "holeL", 0) * unitFactor;
        double shield_hole_dX = m_config.getParameter(prep + "holeDX", 0) * unitFactor;
        double shield_hole_dY = m_config.getParameter(prep + "holeDY", 0) * unitFactor;
        double shield_hole_dZ = m_config.getParameter(prep + "holeDZ", 0) * unitFactor;

        double shield_PHI = m_config.getParameter(prep + "PHI");

        // storable element
        CryostatElement shield;

        shield.transform = G4Translate3D(shield_X0, shield_Y0, shield_Z0);
        shield.transform = shield.transform * G4RotateY3D(shield_PHI / Unit::rad);

        G4Transform3D transform_shield_hole = G4Translate3D(shield_hole_dX, shield_hole_dY, shield_hole_dZ);

        //define geometry
        string geo_shieldx_name = "geo_" + name + "x_name";
        string geo_shield_hole_name = "geo_" + name + "_hole_name";
        string geo_shield_name = "geo_" + name + "_name";

        if (shield_hole_W == 0 || shield_hole_H == 0 || shield_hole_L == 0) {
          G4Box* geo_shield = new G4Box(geo_shield_name, shield_W / 2.0, shield_H / 2.0, shield_L / 2.0);

          shield.geo = geo_shield;
        } else {
          G4Box* geo_shieldx = new G4Box(geo_shieldx_name, shield_W / 2.0, shield_H / 2.0, shield_L / 2.0);
          G4Box* geo_shield_hole = new G4Box(geo_shield_hole_name, shield_hole_W / 2.0, shield_hole_H / 2.0, shield_hole_L / 2.0);
          G4SubtractionSolid* geo_shield = new G4SubtractionSolid(geo_shield_name, geo_shieldx, geo_shield_hole,
                                                                  transform_shield_hole);

          shield.geo = geo_shield;
        }

        string strMat_shield = m_config.getParameterStr(prep + "Material");
        G4Material* mat_shield = Materials::get(strMat_shield);

        string logi_shield_name = "logi_" + name + "_name";
        G4LogicalVolume* logi_shield = new G4LogicalVolume(shield.geo, mat_shield, logi_shield_name);

        shield.logi = logi_shield;

        //put volume
        setColor(*logi_shield, "#0000CC");
        //setVisibility(*logi_shield, false);
        string phys_shield_name = "phys_" + name + "_name";
        new G4PVPlacement(shield.transform, shield.logi, phys_shield_name, &topVolume, false, 0);

        elements[name] = shield;
      }


      // RVC connection structure (simplified shape)
      // FIXME RCV disabled for the moment
      //G4Tubs* geo_rvcR = new G4Tubs("geo_rvcR", 60, 60 + 60, (620 - 560) / 2., 0, 2 * M_PI);
      //G4LogicalVolume* logi_rvcR = new G4LogicalVolume(geo_rvcR, Materials::get("SUS316L"), "logi_rvcR_name");
      //new G4PVPlacement(0, G4ThreeVector(0, 0, (620 + 560) / 2.), logi_rvcR, "phys_rvcR_name", &topVolume, false, 0);

      //G4Tubs* geo_rvcL = new G4Tubs("geo_rvcL", 60, 60 + 60, (-560 - (-620)) / 2., 0, 2 * M_PI);
      //G4LogicalVolume* logi_rvcL = new G4LogicalVolume(geo_rvcL, Materials::get("SUS316L"), "logi_rvcL_name");
      //new G4PVPlacement(0, G4ThreeVector(0, 0, (-620 - 560) / 2.), logi_rvcL, "phys_rvcL_name", &topVolume, false, 0);

      placeHERSleeveBore("QC1LE", elements["D2Ta"].logi, -1);
      placeLERSleeveBore("QC1LP", elements["E2Ta"].logi, -1, 1081.85, 1171.85);
      placeHERSleeveBore("QC1RE", elements["A2Ta"].logi, +1);
      placeLERSleeveBore("QC1RP", elements["B2Ta"].logi, +1, 1082.0, 1172.0);

      //---------------------------
      // for dose simulation
      //---------------------------

      /*
       logi_A1spc1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 101));
       logi_A1spc2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 102));
       logi_A2wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 103));
       logi_A3wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 104));
       logi_A3wal2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 105));
       logi_A4mag1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 106));
       logi_A4mag2p1 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 107));
       logi_A4mag2p2 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 108));
       logi_A4mag2p3 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 109));
       logi_A4mag2p4 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 110));
       logi_A4mag3p1 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 111));
       logi_A4mag3p2 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 112));
       logi_A4mag4p1 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 113));
       logi_A4mag4p2 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 114));
       logi_A4mag4p3 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 115));
       logi_A4mag4p4 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 116));
       logi_A4mag4p5 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 117));
       logi_A4mag4p6 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 118));
       logi_A4mag4p7 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 119));
       logi_A4mag4p8 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 120));
       logi_A4mag4p9 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 121));
       logi_B1spc1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 122));
       logi_B1spc2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 123));
       logi_B2wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 124));
       logi_B3wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 125));
       logi_B3wal2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 126));
       logi_B4mag1p1 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 127));
       logi_B4mag1p2 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 128));
       logi_B4mag1p3 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 129));
       logi_B4mag2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 130));
       logi_B4mag3p1 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 131));
       logi_B4mag3p2 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 132));
       logi_B4mag3p3 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 133));
       logi_B4mag3p4 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 134));
       logi_B4mag3p5 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 135));
       logi_B4mag3p6 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 136));
       logi_B4mag4p1 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 137));
       logi_B4mag4p7 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 138));
       logi_B4mag4p8 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 139));
       logi_B4mag4p9 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 140));
       logi_C1wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 141));
       logi_C1wal2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 142));
       logi_C2spc1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 143));
       logi_C2spc2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 144));
       logi_C2spc3   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 145));
       logi_C3wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 146));
       logi_C3wal2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 147));
       logi_C4spc1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 148));
       logi_C4spc2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 149));
       logi_C5wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 150));
       logi_C5wal2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 151));
       logi_C5wal3   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 152));
       logi_C6spc1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 153));
       logi_C6spc2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 154));
       logi_C7wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 155));
       logi_C7lyr1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 156));
       logi_C7lyr2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 157));
       logi_C7lyr3   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 158));
       logi_C7lyr4   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 159));
       logi_C7lyr5   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 160));
       logi_D1spc1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 161));
       logi_D2wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 162));
       logi_D3wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 163));
       logi_D3wal2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 164));
       logi_D4mag1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 165));
       logi_D4mag2p1 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 166));
       logi_D4mag2p2 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 167));
       logi_D4mag2p3 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 168));
       logi_D4mag2p4 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 169));
       logi_D4mag3p1 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 170));
       logi_D4mag3p2 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 171));
       logi_D4mag3p3 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 172));
       logi_D4mag3p4 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 173));
       logi_D4mag3p5 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 174));
       logi_D4mag3p6 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 175));
       logi_E1spc1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 176));
       logi_E2wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 177));
       logi_E3wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 178));
       logi_E4mag1p1 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 179));
       logi_E4mag1p2 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 180));
       logi_E4mag1p3 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 181));
       logi_E4mag2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 182));
       logi_E4mag3p1 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 183));
       logi_E4mag3p2 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 184));
       logi_E4mag3p3 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 185));
       logi_E4mag3p4 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 186));
       logi_E4mag3p5 ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 187));
       logi_F1wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 188));
       logi_F1wal2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 189));
       logi_F2spc1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 190));
       logi_F2spc2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 191));
       logi_F2spc3   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 192));
       logi_F3wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 193));
       logi_F3wal2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 194));
       logi_F3wal3   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 195));
       logi_F4spc1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 196));
       logi_F5wal1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 197));
       logi_F6spc1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 198));
       logi_F7lyr1   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 199));
       logi_F7lyr2   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 200));
       logi_F7lyr3   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 201));
       logi_F7lyr4   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 202));
       logi_F7lyr5   ->SetSensitiveDetector(new BkgSensitiveDetector("IR", 203));
      */

      if (elements.find("A2wal1") != elements.end() && elements["A2wal1"].logi)
        elements["A2wal1"].logi->SetSensitiveDetector(new BkgSensitiveDetector("IR", 103));
      if (elements.find("B2wal1") != elements.end() && elements["B2wal1"].logi)
        elements["B2wal1"].logi->SetSensitiveDetector(new BkgSensitiveDetector("IR", 124));
      if (elements.find("D2wal1") != elements.end() && elements["D2wal1"].logi)
        elements["D2wal1"].logi->SetSensitiveDetector(new BkgSensitiveDetector("IR", 162));
      if (elements.find("E2wal1") != elements.end() && elements["E2wal1"].logi)
        elements["E2wal1"].logi->SetSensitiveDetector(new BkgSensitiveDetector("IR", 177));

    }
  }
}
