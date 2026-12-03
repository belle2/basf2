/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <analysis/variables/Variables.h>
#include <analysis/variables/BasicParticleInformation.h>
#include <analysis/variables/VertexVariables.h>
#include <analysis/variables/PIDVariables.h>
#include <analysis/variables/TrackVariables.h>

#include <analysis/VariableManager/Manager.h>

#include <analysis/dataobjects/Particle.h>
#include <analysis/dataobjects/ParticleExtraInfoMap.h>
#include <analysis/dataobjects/ParticleList.h>
#include <framework/dataobjects/EventExtraInfo.h>
#include <analysis/utility/ReferenceFrame.h>

#include <framework/datastore/StoreArray.h>
#include <framework/datastore/StoreObjPtr.h>
#include <framework/utilities/TestHelpers.h>
#include <framework/gearbox/Gearbox.h>
#include <framework/gearbox/Const.h>

#include <mdst/dataobjects/MCParticle.h>
#include <mdst/dataobjects/MCParticleGraph.h>
#include <mdst/dataobjects/PIDLikelihood.h>
#include <mdst/dataobjects/Track.h>
#include <mdst/dataobjects/V0.h>
#include <mdst/dataobjects/ECLCluster.h>

#include <gtest/gtest.h>

#include <TMatrixFSym.h>
#include <TRandom3.h>
#include <Math/Cartesian2D.h>
#include <Math/Vector3D.h>
#include <Math/Vector4D.h>
#include <utility>

using namespace std;
using namespace Belle2;
using namespace Belle2::Variable;
using namespace ROOT::Math;

namespace {

  /** test kinematic Variable. */
  TEST(KinematicVariableTest, Variable)
  {

    // Connect gearbox for CMS variables

    Gearbox& gearbox = Gearbox::getInstance();
    gearbox.setBackends({std::string("file:")});
    gearbox.close();
    gearbox.open("geometry/Belle2.xml", false);

    {
      Particle pH({0.290582573157898, 0, 6.99796952744559,  7.004},  11);
      Particle pL({0.166035330010433, 0, -3.99855423973071, 4.002}, -11);

      Particle p({0, 0.999999869440028, 0, 1.0}, -11);
      const double eps = 1e-15;
      UseReferenceFrame<CMSFrame> dummy;

      EXPECT_NEAR(0.0, particlePx(&pH), eps);
      EXPECT_NEAR(0.0, particlePy(&pH), eps);
      EXPECT_NEAR(0.0, particlePx(&pL), eps);
      EXPECT_NEAR(0.0, particlePy(&pL), eps);
      EXPECT_FLOAT_EQ(5.289778893721573, particlePz(&pH));
      EXPECT_FLOAT_EQ(-5.289778893721573, particlePz(&pL));
      EXPECT_FLOAT_EQ(10.579557836806245064 / 2, particleE(&pH));
      EXPECT_FLOAT_EQ(10.579557836806245064 / 2, particleE(&pL));

      EXPECT_FLOAT_EQ(0.999999869440028, particlePy(&p));
    }

    {
      Particle p({ 0.1, -0.4, 0.8, 1.0 }, 411);

      TMatrixFSym error(7);
      error.Zero();
      error(0, 0) = 0.05;
      error(1, 1) = 0.2;
      error(2, 2) = 0.4;
      error(0, 1) = -0.1;
      error(0, 2) = 0.9;
      p.setMomentumVertexErrorMatrix(error);

      EXPECT_FLOAT_EQ(0.9, particleP(&p));
      EXPECT_FLOAT_EQ(1.0, particleE(&p));
      EXPECT_FLOAT_EQ(0.1, particlePx(&p));
      EXPECT_FLOAT_EQ(-0.4, particlePy(&p));
      EXPECT_FLOAT_EQ(0.8, particlePz(&p));
      EXPECT_FLOAT_EQ(0.412310562, particlePt(&p));
      EXPECT_FLOAT_EQ(0.8 / 0.9, particleCosTheta(&p));
      EXPECT_FLOAT_EQ(-1.325817664, particlePhi(&p));

      EXPECT_FLOAT_EQ(0.737446378, particlePErr(&p));
      EXPECT_FLOAT_EQ(sqrt(0.05), particlePxErr(&p));
      EXPECT_FLOAT_EQ(sqrt(0.2), particlePyErr(&p));
      EXPECT_FLOAT_EQ(sqrt(0.4), particlePzErr(&p));
      EXPECT_FLOAT_EQ(0.488093530, particlePtErr(&p));
      EXPECT_FLOAT_EQ(0.156402664, particleCosThetaErr(&p));
      EXPECT_FLOAT_EQ(0.263066820, particlePhiErr(&p));


      {
        UseReferenceFrame<CMSFrame> dummy;
        EXPECT_FLOAT_EQ(0.68174648, particleP(&p));
        EXPECT_FLOAT_EQ(0.80918372, particleE(&p));
        EXPECT_FLOAT_EQ(0.058562335, particlePx(&p));
        EXPECT_FLOAT_EQ(-0.40000001, particlePy(&p));
        EXPECT_FLOAT_EQ(0.5489524, particlePz(&p));
        EXPECT_FLOAT_EQ(0.40426421, particlePt(&p));
        EXPECT_FLOAT_EQ(0.80521482, particleCosTheta(&p));
        EXPECT_FLOAT_EQ(-1.4254233, particlePhi(&p));

        EXPECT_FLOAT_EQ(sqrt(0.2), particlePyErr(&p));
      }

      {
        UseReferenceFrame<RestFrame> dummy(&p);
        EXPECT_ALL_NEAR(particleP(&p), 0.0, 1e-9);
        EXPECT_FLOAT_EQ(0.4358899, particleE(&p));
        EXPECT_ALL_NEAR(0.0, particlePx(&p), 1e-9);
        EXPECT_ALL_NEAR(0.0, particlePy(&p), 1e-9);
        EXPECT_ALL_NEAR(0.0, particlePz(&p), 1e-9);
        EXPECT_ALL_NEAR(0.0, particlePt(&p), 1e-9);

      }

      {
        UseReferenceFrame<LabFrame> dummy;
        EXPECT_FLOAT_EQ(0.9, particleP(&p));
        EXPECT_FLOAT_EQ(1.0, particleE(&p));
        EXPECT_FLOAT_EQ(0.1, particlePx(&p));
        EXPECT_FLOAT_EQ(-0.4, particlePy(&p));
        EXPECT_FLOAT_EQ(0.8, particlePz(&p));
        EXPECT_FLOAT_EQ(0.412310562, particlePt(&p));
        EXPECT_FLOAT_EQ(0.8 / 0.9, particleCosTheta(&p));
        EXPECT_FLOAT_EQ(-1.325817664, particlePhi(&p));

        EXPECT_FLOAT_EQ(0.737446378, particlePErr(&p));
        EXPECT_FLOAT_EQ(sqrt(0.05), particlePxErr(&p));
        EXPECT_FLOAT_EQ(sqrt(0.2), particlePyErr(&p));
        EXPECT_FLOAT_EQ(sqrt(0.4), particlePzErr(&p));
        EXPECT_FLOAT_EQ(0.488093530, particlePtErr(&p));
        EXPECT_FLOAT_EQ(0.156402664, particleCosThetaErr(&p));
        EXPECT_FLOAT_EQ(0.263066820, particlePhiErr(&p));
      }

      {
        UseReferenceFrame<RotationFrame> dummy(XYZVector(1, 0, 0), XYZVector(0, 1, 0), XYZVector(0, 0, 1));
        EXPECT_FLOAT_EQ(0.9, particleP(&p));
        EXPECT_FLOAT_EQ(1.0, particleE(&p));
        EXPECT_FLOAT_EQ(0.1, particlePx(&p));
        EXPECT_FLOAT_EQ(-0.4, particlePy(&p));
        EXPECT_FLOAT_EQ(0.8, particlePz(&p));
        EXPECT_FLOAT_EQ(0.412310562, particlePt(&p));
        EXPECT_FLOAT_EQ(0.8 / 0.9, particleCosTheta(&p));
        EXPECT_FLOAT_EQ(-1.325817664, particlePhi(&p));

        EXPECT_FLOAT_EQ(0.737446378, particlePErr(&p));
        EXPECT_FLOAT_EQ(sqrt(0.05), particlePxErr(&p));
        EXPECT_FLOAT_EQ(sqrt(0.2), particlePyErr(&p));
        EXPECT_FLOAT_EQ(sqrt(0.4), particlePzErr(&p));
        EXPECT_FLOAT_EQ(0.488093530, particlePtErr(&p));
        EXPECT_FLOAT_EQ(0.156402664, particleCosThetaErr(&p));
        EXPECT_FLOAT_EQ(0.263066820, particlePhiErr(&p));

        const auto& frame = ReferenceFrame::GetCurrent();
        EXPECT_FLOAT_EQ(-0.1, frame.getMomentumErrorMatrix(&p)(0, 1));
        EXPECT_FLOAT_EQ(0.9, frame.getMomentumErrorMatrix(&p)(0, 2));
      }

      {
        UseReferenceFrame<RotationFrame> dummy(XYZVector(1, 0, 0), XYZVector(0, 0, -1), XYZVector(0, 1, 0));
        EXPECT_FLOAT_EQ(0.9, particleP(&p));
        EXPECT_FLOAT_EQ(1.0, particleE(&p));
        EXPECT_FLOAT_EQ(0.1, particlePx(&p));
        EXPECT_FLOAT_EQ(-0.8, particlePy(&p));
        EXPECT_FLOAT_EQ(-0.4, particlePz(&p));

        EXPECT_FLOAT_EQ(0.737446378, particlePErr(&p));
        EXPECT_FLOAT_EQ(sqrt(0.05), particlePxErr(&p));
        EXPECT_FLOAT_EQ(sqrt(0.4), particlePyErr(&p));
        EXPECT_FLOAT_EQ(sqrt(0.2), particlePzErr(&p));

        const auto& frame = ReferenceFrame::GetCurrent();
        EXPECT_FLOAT_EQ(-0.9, frame.getMomentumErrorMatrix(&p)(0, 1));
        EXPECT_FLOAT_EQ(-0.1, frame.getMomentumErrorMatrix(&p)(0, 2));
      }

      {
        UseReferenceFrame<CMSRotationFrame> dummy(XYZVector(1, 0, 0), XYZVector(0, 1, 0), XYZVector(0, 0, 1));
        EXPECT_FLOAT_EQ(0.68174648, particleP(&p));
        EXPECT_FLOAT_EQ(0.80918372, particleE(&p));
        EXPECT_FLOAT_EQ(0.058562335, particlePx(&p));
        EXPECT_FLOAT_EQ(-0.40000001, particlePy(&p));
        EXPECT_FLOAT_EQ(0.5489524, particlePz(&p));
        EXPECT_FLOAT_EQ(0.40426421, particlePt(&p));
        EXPECT_FLOAT_EQ(0.80521482, particleCosTheta(&p));
        EXPECT_FLOAT_EQ(-1.4254233, particlePhi(&p));

        EXPECT_FLOAT_EQ(sqrt(0.2), particlePyErr(&p));
      }

      {
        Particle pinv({ -0.1, 0.4, -0.8, 1.0 }, 411);
        UseReferenceFrame<RestFrame> dummy(&pinv);
        Particle p2({ 0.0, 0.0, 0.0, 0.4358899}, 411);
        EXPECT_FLOAT_EQ(0.9, particleP(&p2));
        EXPECT_FLOAT_EQ(1.0, particleE(&p2));
        EXPECT_FLOAT_EQ(0.1, particlePx(&p2));
        EXPECT_FLOAT_EQ(-0.4, particlePy(&p2));
        EXPECT_FLOAT_EQ(0.8, particlePz(&p2));
        EXPECT_FLOAT_EQ(0.412310562, particlePt(&p2));
        EXPECT_FLOAT_EQ(0.8 / 0.9, particleCosTheta(&p2));
        EXPECT_FLOAT_EQ(-1.325817664, particlePhi(&p2));
      }
    }

    {
      Particle p({ 0.0, 0.0, 0.0, 0.0 }, 411);
      EXPECT_FLOAT_EQ(0.0, particleP(&p));
      EXPECT_FLOAT_EQ(0.0, particleE(&p));
      EXPECT_FLOAT_EQ(0.0, particlePx(&p));
      EXPECT_FLOAT_EQ(0.0, particlePy(&p));
      EXPECT_FLOAT_EQ(0.0, particlePz(&p));
      EXPECT_FLOAT_EQ(0.0, particlePt(&p));
      EXPECT_FLOAT_EQ(1.0, particleCosTheta(&p));
      EXPECT_FLOAT_EQ(0.0, particlePhi(&p));

      UseReferenceFrame<CMSFrame> dummy;
      EXPECT_FLOAT_EQ(0.0, particleP(&p));
      EXPECT_FLOAT_EQ(0.0, particleE(&p));
      EXPECT_FLOAT_EQ(0.0, particlePx(&p));
      EXPECT_FLOAT_EQ(0.0, particlePy(&p));
      EXPECT_FLOAT_EQ(0.0, particlePz(&p));
      EXPECT_FLOAT_EQ(0.0, particlePt(&p));
      EXPECT_FLOAT_EQ(1.0, particleCosTheta(&p));
      EXPECT_FLOAT_EQ(0.0, particlePhi(&p));
    }

    {
      DataStore::Instance().setInitializeActive(true);
      StoreArray<Particle> particles;
      particles.registerInDataStore();
      DataStore::Instance().setInitializeActive(false);
      PCmsLabTransform T;
      PxPyPzEVector vec0 = {0.0, 0.0, 0.0, T.getCMSEnergy()};
      PxPyPzEVector vec1 = {0.0, +0.332174566, 0.0, T.getCMSEnergy() / 2.};
      PxPyPzEVector vec2 = {0.0, -0.332174566, 0.0, T.getCMSEnergy() / 2.};
      Particle* p0 = particles.appendNew(Particle(T.rotateCmsToLab() * vec0, 22));
      const Particle* p1 = particles.appendNew(Particle(T.rotateCmsToLab() * vec1, 22, Particle::c_Unflavored, Particle::c_Undefined, 1));
      const Particle* p2 = particles.appendNew(Particle(T.rotateCmsToLab() * vec2, 22, Particle::c_Unflavored, Particle::c_Undefined, 2));

      p0->appendDaughter(p1->getArrayIndex());
      p0->appendDaughter(p2->getArrayIndex());

      EXPECT_ALL_NEAR(m2RecoilSignalSide(p0), 0.0, 1e-7);
    }


  }


  TEST(VertexVariableTest, Variable)
  {

    // Connect gearbox for CMS variables

    Gearbox& gearbox = Gearbox::getInstance();
    gearbox.setBackends({std::string("file:")});
    gearbox.close();
    gearbox.open("geometry/Belle2.xml", false);

    Particle p({ 0.1, -0.4, 0.8, 1.0 }, 11);
    p.setPValue(0.5);
    p.setVertex(XYZVector(1.0, 2.0, 2.0));

    EXPECT_FLOAT_EQ(1.0, particleDX(&p));
    EXPECT_FLOAT_EQ(2.0, particleDY(&p));
    EXPECT_FLOAT_EQ(2.0, particleDZ(&p));
    EXPECT_FLOAT_EQ(std::sqrt(5.0), particleDRho(&p));
    EXPECT_FLOAT_EQ(3.0, particleDistance(&p));
    EXPECT_FLOAT_EQ(0.5, particlePvalue(&p));

    {
      UseReferenceFrame<CMSFrame> dummy;
      EXPECT_FLOAT_EQ(1.026177, particleDX(&p));
      EXPECT_FLOAT_EQ(2.0, particleDY(&p));
      EXPECT_FLOAT_EQ(2.2568872, particleDZ(&p));
      EXPECT_FLOAT_EQ(hypot(2.0, 1.026177), particleDRho(&p));
      EXPECT_FLOAT_EQ(3.1853695, particleDistance(&p));
      EXPECT_FLOAT_EQ(0.5, particlePvalue(&p));
    }

    {
      Particle p2({ 0.1, -0.4, 0.8, 1.0 }, 11);
      p2.setPValue(0.5);
      p2.setVertex(XYZVector(1.0, 2.0, 2.0));

      UseReferenceFrame<RestFrame> dummy(&p2);
      EXPECT_FLOAT_EQ(0.0, particleDX(&p));
      EXPECT_FLOAT_EQ(0.0, particleDY(&p));
      EXPECT_FLOAT_EQ(0.0, particleDZ(&p));
      EXPECT_FLOAT_EQ(0.0, particleDRho(&p));
      EXPECT_FLOAT_EQ(0.0, particleDistance(&p));
      EXPECT_FLOAT_EQ(0.5, particlePvalue(&p));
    }

    /* Test with a distance between mother and daughter vertex. One
     * has to calculate the result by hand to test the code....

    {
      Particle p2({ 0.0 , 1.0, 0.0, 1.0 }, 11);
      p2.setPValue(0.5);
      p2.setVertex(XYZVector(1.0, 0.0, 2.0));

      UseReferenceFrame<RestFrame> dummy(&p2);
      EXPECT_FLOAT_EQ(0.0, particleDX(&p));
      EXPECT_FLOAT_EQ(2.0, particleDY(&p));
      EXPECT_FLOAT_EQ(0.0, particleDZ(&p));
      EXPECT_FLOAT_EQ(2.0, particleDRho(&p));
      EXPECT_FLOAT_EQ(2.0, particleDistance(&p));
      EXPECT_FLOAT_EQ(0.5, particlePvalue(&p));
    }
         */

  }

  TEST(TrackVariablesTest, Variable)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<TrackFitResult> myResults;
    StoreArray<Track> myTracks;
    StoreArray<V0> myV0s;
    StoreArray<Particle> myParticles;
    myResults.registerInDataStore();
    myTracks.registerInDataStore();
    myV0s.registerInDataStore();
    myParticles.registerInDataStore();
    DataStore::Instance().setInitializeActive(false);

    TRandom3 generator;

    const float pValue = 0.5;
    const float bField = 1.5;
    const int charge = 1;
    TMatrixDSym cov6(6);

    // Generate a random put orthogonal pair of vectors in the r-phi plane
    ROOT::Math::Cartesian2D d(generator.Uniform(-1, 1), generator.Uniform(-1, 1));
    ROOT::Math::Cartesian2D pt(generator.Uniform(-1, 1), generator.Uniform(-1, 1));
    d.SetXY(d.X(), -(d.X()*pt.X()) / pt.Y());

    // Add a random z component
    ROOT::Math::XYZVector position(d.X(), d.Y(), generator.Uniform(-1, 1));
    ROOT::Math::XYZVector momentum(pt.X(), pt.Y(), generator.Uniform(-1, 1));

    auto CDCValue = static_cast<unsigned long long int>(0x300000000000000);

    myResults.appendNew(position, momentum, cov6, charge, Const::electron, pValue, bField, CDCValue, 16777215, 0);
    Track mytrack;
    mytrack.setTrackFitResultIndex(Const::electron, 0);
    Track* savedTrack = myTracks.appendNew(mytrack);

    Particle* part = myParticles.appendNew(savedTrack, Const::ChargedStable(11));

    const Manager::Var* vIsFromECL = Manager::Instance().getVariable("isFromECL");
    const Manager::Var* vIsFromKLM = Manager::Instance().getVariable("isFromKLM");
    const Manager::Var* vIsFromTrack = Manager::Instance().getVariable("isFromTrack");
    const Manager::Var* vIsFromV0 = Manager::Instance().getVariable("isFromV0");

    EXPECT_TRUE(std::get<bool>(vIsFromTrack->function(part)));
    EXPECT_FALSE(std::get<bool>(vIsFromECL->function(part)));
    EXPECT_FALSE(std::get<bool>(vIsFromKLM->function(part)));
    EXPECT_FALSE(std::get<bool>(vIsFromV0->function(part)));
    EXPECT_FLOAT_EQ(0.5, trackPValue(part));
    EXPECT_FLOAT_EQ(position.Z(), trackZ0(part));
    EXPECT_FLOAT_EQ(position.Rho(), trackD0(part));
    EXPECT_FLOAT_EQ(particleDRho(part), std::fabs(trackD0FromIP(part)));
    EXPECT_FLOAT_EQ(particleDZ(part), trackZ0FromIP(part));
    EXPECT_FLOAT_EQ(3, trackNCDCHits(part));
    EXPECT_FLOAT_EQ(24, trackNSVDHits(part));
    EXPECT_FLOAT_EQ(12, trackNPXDHits(part));

    //-----------------------------------------------------------------------
    // now add another track and mock up a V0 and a V0-based particle
    myResults.appendNew(position, momentum, cov6, charge * -1,
                        Const::electron, pValue, bField, CDCValue, 16777215, 0);
    Track secondTrack;
    secondTrack.setTrackFitResultIndex(Const::electron, 1);
    Track* savedTrack2 = myTracks.appendNew(secondTrack);
    myParticles.appendNew(savedTrack2, Const::ChargedStable(11));
    myV0s.appendNew(V0(std::pair(savedTrack, myResults[0]), std::pair(savedTrack2, myResults[1]), 0.0, 0.0, 0.0));
    const PxPyPzEVector v0Momentum(2 * momentum.X(), 2 * momentum.Y(), 2 * momentum.Z(), (momentum * 2).R());
    auto v0particle = myParticles.appendNew(v0Momentum, 22,
                                            Particle::c_Unflavored, Particle::c_V0, 0);
    v0particle->appendDaughter(0, false);
    v0particle->appendDaughter(1, false);
    //-----------------------------------------------------------------------

    EXPECT_FALSE(std::get<bool>(vIsFromTrack->function(v0particle)));
    EXPECT_FALSE(std::get<bool>(vIsFromECL->function(v0particle)));
    EXPECT_FALSE(std::get<bool>(vIsFromKLM->function(v0particle)));
    EXPECT_TRUE(std::get<bool>(vIsFromV0->function(v0particle)));

    const Manager::Var* vNDaughters = Manager::Instance().getVariable("nDaughters");
    EXPECT_EQ(std::get<int>(vNDaughters->function(v0particle)), 2);
  }

  class MCTruthVariablesTest : public ::testing::Test {
  protected:
    void SetUp() override
    {
      // datastore things
      DataStore::Instance().setInitializeActive(true);

      // needed to mock up
      StoreArray<ECLCluster> clusters;
      StoreArray<MCParticle> mcparticles;
      StoreArray<Track> tracks;
      StoreArray<TrackFitResult> trackfits;
      StoreArray<Particle> particles;

      // register the arrays
      clusters.registerInDataStore();
      mcparticles.registerInDataStore();
      tracks.registerInDataStore();
      trackfits.registerInDataStore();
      particles.registerInDataStore();

      // register the relations for mock up mcmatching
      clusters.registerRelationTo(mcparticles);
      tracks.registerRelationTo(mcparticles);
      particles.registerRelationTo(mcparticles);

      // register the relation for mock up track <--> cluster matching
      //clusters.registerRelationTo(tracks);
      tracks.registerRelationTo(clusters);

      // end datastore things
      DataStore::Instance().setInitializeActive(false);

      /* mock up an electron (track with a cluster AND a track-cluster match)
       * and a photon (cluster, no track) and MCParticles for both
       *
       * this assumes that everything (tracking, clustering, track-cluster
       * matching *and* mcmatching all worked)
       *
       * this can be extended to pions, kaons, etc but leave it simple for now
       */

      // create the true underlying mcparticles
      auto* true_photon = mcparticles.appendNew(MCParticle());
      true_photon->setPDG(Const::photon.getPDGCode());
      auto* true_electron = mcparticles.appendNew(MCParticle());
      true_electron->setPDG(Const::electron.getPDGCode());
      auto* true_pion = mcparticles.appendNew(MCParticle());
      true_pion->setPDG(-Const::pion.getPDGCode());

      // create the reco clusters
      auto* cl0 = clusters.appendNew(ECLCluster());
      cl0->setEnergy(1.0);
      cl0->setHypothesis(ECLCluster::EHypothesisBit::c_nPhotons);
      cl0->setClusterId(0);

      auto* cl1 = clusters.appendNew(ECLCluster());
      cl1->setEnergy(0.5);
      cl1->setHypothesis(ECLCluster::EHypothesisBit::c_nPhotons);
      cl1->setClusterId(1);

      // create a reco track (one has to also mock up a track fit result)
      TMatrixDSym cov(6);
      trackfits.appendNew(
        ROOT::Math::XYZVector(), ROOT::Math::XYZVector(), cov, -1, Const::electron, 0.5, 1.5,
        static_cast<unsigned long long int>(0x300000000000000), 16777215, 0);
      auto* electron_tr = tracks.appendNew(Track());
      electron_tr->setTrackFitResultIndex(Const::electron, 0);
      electron_tr->addRelationTo(cl1);  // a track <--> cluster match

      TMatrixDSym cov1(6);
      trackfits.appendNew(
        ROOT::Math::XYZVector(), ROOT::Math::XYZVector(), cov1, -1, Const::pion, 0.51, 1.5,
        static_cast<unsigned long long int>(0x300000000000000), 16777215, 0);
      auto* pion_tr = tracks.appendNew(Track());
      pion_tr->setTrackFitResultIndex(Const::pion, 0);
      pion_tr->addRelationTo(cl1);  // a track <--> cluster match

      // now set mcmatch relations
      cl0->addRelationTo(true_photon,   12.3);
      cl0->addRelationTo(true_electron,  2.3);
      cl1->addRelationTo(true_electron, 45.6);
      cl1->addRelationTo(true_photon,    5.6);
      cl1->addRelationTo(true_pion,     15.6);

      electron_tr->addRelationTo(true_electron);
      pion_tr->addRelationTo(true_pion);

      // create belle2::Particles from the mdst objects
      const auto* photon = particles.appendNew(Particle(cl0));
      const auto* electron = particles.appendNew(Particle(electron_tr, Const::electron));
      const auto* pion = particles.appendNew(Particle(pion_tr, Const::pion));
      const auto* misid_photon = particles.appendNew(Particle(cl1));

      // now set mcmatch relations
      photon->addRelationTo(true_photon);
      electron->addRelationTo(true_electron);
      pion->addRelationTo(true_pion);
      misid_photon->addRelationTo(true_electron); // assume MC matching caught this
    }

    void TearDown() override
    {
      DataStore::Instance().reset();
    }
  };

  TEST_F(MCTruthVariablesTest, mcCosThetaBetweenParticleAndNominalB)
  {
    DataStore::Instance().reset();
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles;
    StoreArray<Particle> particles;
    particles.registerInDataStore();
    mcParticles.registerInDataStore();
    particles.registerRelationTo(mcParticles);
    DataStore::Instance().setInitializeActive(false);

    // Create MC graph for B- -> (D0 ->  K- e+ nu_e) pi-
    MCParticleGraph mcGraph;

    MCParticleGraph::GraphParticle& graphParticleMother = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleDaughter1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleDaughter2 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleGranddaughter1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleGranddaughter2 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleGranddaughter3 = mcGraph.addParticle();

    graphParticleDaughter1.comesFrom(graphParticleMother);
    graphParticleDaughter2.comesFrom(graphParticleMother);
    graphParticleGranddaughter1.comesFrom(graphParticleDaughter1);
    graphParticleGranddaughter2.comesFrom(graphParticleDaughter1);
    graphParticleGranddaughter3.comesFrom(graphParticleDaughter1);

    graphParticleMother.setPDG(-521);
    graphParticleDaughter1.setPDG(421);
    graphParticleDaughter2.setPDG(-Const::pion.getPDGCode());
    graphParticleGranddaughter1.setPDG(-Const::kaon.getPDGCode());
    graphParticleGranddaughter2.setPDG(-Const::electron.getPDGCode());
    graphParticleGranddaughter3.setPDG(12);

    // Create the two 4-vectors that will factor into calculation, and set a mass that corresponds
    // to the length of the 4-vector
    PCmsLabTransform T;
    graphParticleMother.set4Vector(T.rotateCmsToLab() * PxPyPzEVector(3.0, 4.0, 5.0, 18.0));
    graphParticleGranddaughter3.set4Vector(T.rotateCmsToLab() * PxPyPzEVector(0.0, 0.0, 5.0, 5.0));
    graphParticleMother.setMass(16.55294535724685);

    // The following masses and momenta do not factor into the calculation, but we will set them non-zero
    PxPyPzEVector dummyP4(1, 2, 1, 5);
    double dummyM = 4.3589;
    graphParticleDaughter1.set4Vector(dummyP4);
    graphParticleDaughter1.setMass(dummyM);
    graphParticleDaughter2.set4Vector(dummyP4);
    graphParticleDaughter2.setMass(dummyM);
    graphParticleGranddaughter1.set4Vector(dummyP4);
    graphParticleGranddaughter1.setMass(dummyM);
    graphParticleGranddaughter2.set4Vector(dummyP4);
    graphParticleGranddaughter2.setMass(dummyM);

    mcGraph.generateList();

    // Create mockup particles and add relations to MC particles
    auto* pMother = particles.appendNew(dummyP4, -521);
    pMother->addRelationTo(mcParticles[0]);

    particles.appendNew(dummyP4, 421)->addRelationTo(mcParticles[1]);
    particles.appendNew(dummyP4, -211)->addRelationTo(mcParticles[2]);
    particles.appendNew(dummyP4, -321)->addRelationTo(mcParticles[3]);
    particles.appendNew(dummyP4, -11)->addRelationTo(mcParticles[4]);
    particles.appendNew(dummyP4, 12)->addRelationTo(mcParticles[5]);

    double E_B = T.getCMSEnergy() / 2.0;
    double M_B = pMother->getPDGMass();
    double p_B = std::sqrt(E_B * E_B - M_B * M_B);

    PxPyPzEVector p4_Y_CMS = T.rotateLabToCms() * (graphParticleMother.get4Vector() - graphParticleGranddaughter3.get4Vector());
    double E_Y = p4_Y_CMS.E(); // E_Mother - E_Granddaughter3
    double p_Y = p4_Y_CMS.P(); // |p_Mother - p_Granddaughter3|
    double M_Y = p4_Y_CMS.M(); // sqrt((p4_Mother - p4_Granddaughter3)^2)

    double expectedCosBY = (2 * E_B * E_Y - M_B * M_B - M_Y * M_Y) / (2 * p_B * p_Y);

    const auto* mcCosBY = Manager::Instance().getVariable("mcCosThetaBetweenParticleAndNominalB");

    EXPECT_NEAR(std::get<double>(mcCosBY->function(pMother)), expectedCosBY, 1e-4);
  }

  TEST_F(MCTruthVariablesTest, ECLMCMatchWeightVariable)
  {
    StoreArray<Particle> particles{};
    const auto* photon = particles[0];
    const auto* electron = particles[1];
    const auto* pion = particles[2];

    const auto* weight = Manager::Instance().getVariable("clusterMCMatchWeight");
    EXPECT_FLOAT_EQ(std::get<double>(weight->function(photon)),   12.3);
    EXPECT_FLOAT_EQ(std::get<double>(weight->function(electron)), 45.6);
    EXPECT_FLOAT_EQ(std::get<double>(weight->function(pion)), 15.6);
  }

  TEST_F(MCTruthVariablesTest, ECLBestMCMatchVariables)
  {
    StoreArray<Particle> particles{};
    const auto* photon = particles[0];
    const auto* electron = particles[1];
    const auto* pion = particles[2];
    const auto* misid_photon = particles[3];


    const auto* pdgcode = Manager::Instance().getVariable("clusterBestMCPDG");
    EXPECT_EQ(std::get<double>(pdgcode->function(photon)),       Const::photon.getPDGCode());
    EXPECT_EQ(std::get<double>(pdgcode->function(electron)),     Const::electron.getPDGCode());
    EXPECT_EQ(std::get<double>(pdgcode->function(pion)),     Const::electron.getPDGCode());
    EXPECT_EQ(std::get<double>(pdgcode->function(misid_photon)), Const::electron.getPDGCode());

    const auto* weight = Manager::Instance().getVariable("clusterBestMCMatchWeight");
    EXPECT_FLOAT_EQ(std::get<double>(weight->function(photon)),       12.3);
    EXPECT_FLOAT_EQ(std::get<double>(weight->function(electron)),     45.6);
    EXPECT_FLOAT_EQ(std::get<double>(weight->function(pion)),     45.6);
    EXPECT_FLOAT_EQ(std::get<double>(weight->function(misid_photon)), 45.6);
  }


  class EventVariableTest : public ::testing::Test {
  protected:
    /** register Particle array. */
    void SetUp() override
    {
      DataStore::Instance().setInitializeActive(true);
      StoreArray<Particle>().registerInDataStore();
      StoreArray<MCParticle>().registerInDataStore();
      DataStore::Instance().setInitializeActive(false);

    }

    /** clear datastore */
    void TearDown() override
    {
      DataStore::Instance().reset();
    }
  };

  TEST_F(EventVariableTest, ExperimentRunEventDateAndTime)
  {
    const Manager::Var* exp = Manager::Instance().getVariable("expNum");
    const Manager::Var* run = Manager::Instance().getVariable("runNum");
    const Manager::Var* evt = Manager::Instance().getVariable("evtNum");
    const Manager::Var* date = Manager::Instance().getVariable("date");
    const Manager::Var* year = Manager::Instance().getVariable("year");
    const Manager::Var* time = Manager::Instance().getVariable("eventTimeSeconds");

    // there is no EventMetaData so expect nan
    EXPECT_FALSE(std::get<double>(date->function(nullptr)) == std::get<double>(date->function(nullptr)));
    EXPECT_FALSE(std::get<double>(year->function(nullptr)) == std::get<double>(year->function(nullptr)));
    EXPECT_FALSE(std::get<double>(time->function(nullptr)) == std::get<double>(time->function(nullptr)));

    DataStore::Instance().setInitializeActive(true);
    StoreObjPtr<EventMetaData> evtMetaData;
    evtMetaData.registerInDataStore();
    DataStore::Instance().setInitializeActive(false);
    evtMetaData.create();
    evtMetaData->setExperiment(1337);
    evtMetaData->setRun(12345);
    evtMetaData->setEvent(54321);
    evtMetaData->setTime(1288569600e9);
    // 01/11/2010 is the date TDR was uploaded to arXiv ... experiment's birthday?


    // -
    EXPECT_EQ(std::get<int>(exp->function(nullptr)), 1337);
    EXPECT_EQ(std::get<int>(run->function(nullptr)), 12345);
    EXPECT_EQ(std::get<int>(evt->function(nullptr)), 54321);
    EXPECT_FLOAT_EQ(std::get<double>(date->function(nullptr)), 20101101.);
    EXPECT_FLOAT_EQ(std::get<double>(year->function(nullptr)), 2010.);
    EXPECT_FLOAT_EQ(std::get<double>(time->function(nullptr)), 1288569600);
  }

  TEST_F(EventVariableTest, TestGlobalCounters)
  {
    StoreArray<MCParticle> mcParticles; // empty
    const Manager::Var* var = Manager::Instance().getVariable("nMCParticles");
    EXPECT_EQ(std::get<int>(var->function(nullptr)), 0);

    for (unsigned i = 0; i < 10; ++i)
      mcParticles.appendNew();

    EXPECT_EQ(std::get<int>(var->function(nullptr)), 10);

    // TODO: add other counters nTracks etc in here
  }

  TEST_F(EventVariableTest, TestIfContinuumEvent_ForContinuumEvent)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles;
    StoreArray<Particle> particles;
    particles.registerRelationTo(mcParticles);
    DataStore::Instance().setInitializeActive(false);

    auto* mcParticle = mcParticles.appendNew();
    mcParticle->setPDG(Const::electron.getPDGCode());
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    auto* p1 = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    p1->addRelationTo(mcParticle);

    mcParticle = mcParticles.appendNew();
    mcParticle->setPDG(-Const::electron.getPDGCode());
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    auto* p2 = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    p2->addRelationTo(mcParticle);

    const Manager::Var* var = Manager::Instance().getVariable("isContinuumEvent");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::get<bool>(var->function(p1)));
    EXPECT_TRUE(std::get<bool>(var->function(p2)));
    const Manager::Var* varNotContinuum = Manager::Instance().getVariable("isNotContinuumEvent");
    ASSERT_NE(varNotContinuum, nullptr);
    EXPECT_FALSE(std::get<bool>(varNotContinuum->function(p1)));
    EXPECT_FALSE(std::get<bool>(varNotContinuum->function(p2)));
  }

  TEST_F(EventVariableTest, TestIfContinuumEvent_ForUpsilon4SEvent)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles2;
    StoreArray<Particle> particles2;
    particles2.registerRelationTo(mcParticles2);
    DataStore::Instance().setInitializeActive(false);

    auto* mcParticle = mcParticles2.appendNew();
    mcParticle->setPDG(Const::photon.getPDGCode());
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    auto* p3 = particles2.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    p3->addRelationTo(mcParticle);

    mcParticle = mcParticles2.appendNew();
    mcParticle->setPDG(300553);
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    auto* p4 = particles2.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 300553);
    p4->addRelationTo(mcParticle);

    const Manager::Var* var2 = Manager::Instance().getVariable("isContinuumEvent");
    ASSERT_NE(var2, nullptr);
    EXPECT_FALSE(std::get<bool>(var2->function(p3)));
    EXPECT_FALSE(std::get<bool>(var2->function(p4)));
    const Manager::Var* var2N = Manager::Instance().getVariable("isNotContinuumEvent");
    ASSERT_NE(var2N, nullptr);
    EXPECT_TRUE(std::get<bool>(var2N->function(p3)));
    EXPECT_TRUE(std::get<bool>(var2N->function(p4)));
  }

  TEST_F(EventVariableTest, TestIfContinuumEvent_ForWrongReconstructedUpsilon4SEvent)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles3;
    StoreArray<Particle> particles3;
    particles3.registerRelationTo(mcParticles3);
    DataStore::Instance().setInitializeActive(false);

    auto* mcParticle = mcParticles3.appendNew();
    mcParticle->setPDG(Const::photon.getPDGCode());
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    auto* p5 = particles3.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    p5->addRelationTo(mcParticle);

    mcParticle = mcParticles3.appendNew();
    mcParticle->setPDG(300553);
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    auto* p6 = particles3.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 15);
    p6->addRelationTo(mcParticle);

    const Manager::Var* var3 = Manager::Instance().getVariable("isContinuumEvent");
    ASSERT_NE(var3, nullptr);
    EXPECT_FALSE(std::get<bool>(var3->function(p5)));
    EXPECT_FALSE(std::get<bool>(var3->function(p6)));
    const Manager::Var* var3N = Manager::Instance().getVariable("isNotContinuumEvent");
    ASSERT_NE(var3N, nullptr);
    EXPECT_TRUE(std::get<bool>(var3N->function(p5)));
    EXPECT_TRUE(std::get<bool>(var3N->function(p6)));
  }


  class MetaVariableTest : public ::testing::Test {
  protected:
    /** register Particle array. */
    void SetUp() override
    {
      DataStore::Instance().setInitializeActive(true);
      StoreArray<Particle>().registerInDataStore();
      StoreArray<MCParticle>().registerInDataStore();
      DataStore::Instance().setInitializeActive(false);
    }

    /** clear datastore */
    void TearDown() override
    {
      DataStore::Instance().reset();
    }
  };

  TEST_F(MetaVariableTest, countDaughters)
  {
    PxPyPzEVector momentum;
    const int nDaughters = 6;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(1, 0, 0, 3.0), (i % 2) ? 211 : -211);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("countDaughters(charge > 0)");
    ASSERT_NE(var, nullptr);
    EXPECT_EQ(std::get<int>(var->function(p)), 3);

    var = Manager::Instance().getVariable("countDaughters(abs(charge) > 0)");
    ASSERT_NE(var, nullptr);
    EXPECT_EQ(std::get<int>(var->function(p)), 6);

  }

  TEST_F(MetaVariableTest, useRestFrame)
  {
    Gearbox& gearbox = Gearbox::getInstance();
    gearbox.setBackends({std::string("file:")});
    gearbox.close();
    gearbox.open("geometry/Belle2.xml", false);

    Particle p({ 0.1, -0.4, 0.8, 1.0 }, 411);
    p.setVertex(XYZVector(1.0, 2.0, 2.0));

    const Manager::Var* var = Manager::Instance().getVariable("p");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.9);

    var = Manager::Instance().getVariable("E");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.0);

    var = Manager::Instance().getVariable("distance");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 3.0);

    var = Manager::Instance().getVariable("useRestFrame(p)");
    ASSERT_NE(var, nullptr);
    EXPECT_NEAR(std::get<double>(var->function(&p)), 0.0, 1e-9);

    var = Manager::Instance().getVariable("useRestFrame(E)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.4358899);

    var = Manager::Instance().getVariable("useRestFrame(distance)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.0);
  }

  TEST_F(MetaVariableTest, useLabFrame)
  {
    Particle p({ 0.1, -0.4, 0.8, 1.0 }, 411);
    p.setVertex(XYZVector(1.0, 2.0, 2.0));

    const Manager::Var* var = Manager::Instance().getVariable("p");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.9);

    var = Manager::Instance().getVariable("E");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.0);

    var = Manager::Instance().getVariable("distance");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 3.0);

    var = Manager::Instance().getVariable("useLabFrame(p)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.9);

    var = Manager::Instance().getVariable("useLabFrame(E)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.0);

    var = Manager::Instance().getVariable("useLabFrame(distance)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 3.0);
  }

  TEST_F(MetaVariableTest, useCMSFrame)
  {
    Gearbox& gearbox = Gearbox::getInstance();
    gearbox.setBackends({std::string("file:")});
    gearbox.close();
    gearbox.open("geometry/Belle2.xml", false);

    Particle p({ 0.1, -0.4, 0.8, 1.0 }, 411);
    p.setVertex(XYZVector(1.0, 2.0, 2.0));

    const Manager::Var* var = Manager::Instance().getVariable("p");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.9);

    var = Manager::Instance().getVariable("E");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.0);

    var = Manager::Instance().getVariable("distance");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 3.0);

    var = Manager::Instance().getVariable("useCMSFrame(p)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)),  0.68174650327489894064);

    var = Manager::Instance().getVariable("useCMSFrame(E)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.80918372124478121776);

    var = Manager::Instance().getVariable("useCMSFrame(distance)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 3.1853695);
  }

  TEST_F(MetaVariableTest, useTagSideRecoilRestFrame)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<Particle> particles;
    DataStore::Instance().setInitializeActive(false);
    PCmsLabTransform T;
    PxPyPzEVector vec0 = {0.0, 0.0, 0.0, T.getCMSEnergy()};
    PxPyPzEVector vec1 = {0.0, +0.332174566, 0.0, T.getCMSEnergy() / 2.};
    PxPyPzEVector vec2 = {0.0, -0.332174566, 0.0, T.getCMSEnergy() / 2.};
    Particle* p0 = particles.appendNew(Particle(T.rotateCmsToLab() * vec0, 300553));
    const Particle* p1 = particles.appendNew(Particle(T.rotateCmsToLab() * vec1, 511, Particle::c_Unflavored, Particle::c_Undefined,
                                                      1));
    const Particle* p2 = particles.appendNew(Particle(T.rotateCmsToLab() * vec2, -511, Particle::c_Unflavored, Particle::c_Undefined,
                                                      2));

    p0->appendDaughter(p1->getArrayIndex());
    p0->appendDaughter(p2->getArrayIndex());

    const Manager::Var* var = Manager::Instance().getVariable("useTagSideRecoilRestFrame(daughter(1, p), 0)");
    ASSERT_NE(var, nullptr);
    EXPECT_NEAR(std::get<double>(var->function(p0)), 0., 1e-6);

    var = Manager::Instance().getVariable("useTagSideRecoilRestFrame(daughter(1, px), 0)");
    ASSERT_NE(var, nullptr);
    EXPECT_NEAR(std::get<double>(var->function(p0)), 0., 1e-6);

    var = Manager::Instance().getVariable("useTagSideRecoilRestFrame(daughter(1, py), 0)");
    ASSERT_NE(var, nullptr);
    EXPECT_NEAR(std::get<double>(var->function(p0)), 0., 1e-6);

    var = Manager::Instance().getVariable("useTagSideRecoilRestFrame(daughter(1, pz), 0)");
    ASSERT_NE(var, nullptr);
    EXPECT_NEAR(std::get<double>(var->function(p0)), 0., 1e-6);

    var = Manager::Instance().getVariable("useTagSideRecoilRestFrame(daughter(1, E), 0)");
    ASSERT_NE(var, nullptr);
    EXPECT_NEAR(std::get<double>(var->function(p0)), p1->getMass(), 1e-6);
  }

  TEST_F(MetaVariableTest, useMCancestorBRestFrame)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<Particle> particles;
    StoreArray<MCParticle> mcparticles;
    particles.registerRelationTo(mcparticles);
    MCParticleGraph mcGraph;
    // MC mother of the MC particle
    MCParticleGraph::GraphParticle& mcMother = mcGraph.addParticle();
    // MC particle of the reconstructed one
    MCParticleGraph::GraphParticle& mcParticle = mcGraph.addParticle();
    mcParticle.comesFrom(mcMother);
    mcGraph.generateList();
    // Reconstructed particle
    Particle particle({ 0.1, -0.4, 0.8, 1.0 }, 411);
    auto* p = particles.appendNew(particle);
    p->setVertex(XYZVector(1.0, 2.0, 2.0));
    p->addRelationTo(mcparticles[1]);

    mcparticles[1]->setPDG(411);

    // MC mother of the MC particle
    mcparticles[0]->setMomentum(XYZVector(0.0, 0.0, 0.1));
    mcparticles[0]->setStatus(MCParticle::c_PrimaryParticle);
    mcparticles[0]->setPDG(511);
    mcparticles[0]->setMassFromPDG();
    DataStore::Instance().setInitializeActive(false);

    const Manager::Var* var = Manager::Instance().getVariable("useMCancestorBRestFrame(p)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 0.88333338);

    var = Manager::Instance().getVariable("useMCancestorBRestFrame(E)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 0.98502684);

    var = Manager::Instance().getVariable("useMCancestorBRestFrame(distance)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 3.0007174);
  }

  TEST_F(MetaVariableTest, extraInfo)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreObjPtr<ParticleExtraInfoMap>().registerInDataStore();
    DataStore::Instance().setInitializeActive(false);
    Particle p({ 0.1, -0.4, 0.8, 1.0 }, 11);
    p.addExtraInfo("pi", 3.14);

    const Manager::Var* var = Manager::Instance().getVariable("extraInfo(pi)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 3.14);

    // If nullptr is given, NaN is returned
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(nullptr))));
  }

  TEST_F(MetaVariableTest, eventExtraInfo)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreObjPtr<EventExtraInfo> eventExtraInfo;
    eventExtraInfo.registerInDataStore();
    DataStore::Instance().setInitializeActive(false);
    if (not eventExtraInfo.isValid())
      eventExtraInfo.create();
    eventExtraInfo->addExtraInfo("pi", 3.14);
    const Manager::Var* var = Manager::Instance().getVariable("eventExtraInfo(pi)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(nullptr)), 3.14);
  }

  TEST_F(MetaVariableTest, eventCached)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreObjPtr<EventExtraInfo> eventExtraInfo;
    eventExtraInfo.registerInDataStore();
    DataStore::Instance().setInitializeActive(false);
    const Manager::Var* var = Manager::Instance().getVariable("eventCached(constant(3.14))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(nullptr)), 3.14);
    EXPECT_TRUE(eventExtraInfo.isValid());
    EXPECT_TRUE(eventExtraInfo->hasExtraInfo("__constant__bo3__pt14__bc"));
    EXPECT_FLOAT_EQ(eventExtraInfo->getExtraInfo("__constant__bo3__pt14__bc"), 3.14);
    eventExtraInfo->addExtraInfo("__eventExtraInfo__bopi__bc", 3.14);
    var = Manager::Instance().getVariable("eventCached(eventExtraInfo(pi))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(nullptr)), 3.14);
  }

  TEST_F(MetaVariableTest, particleCached)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreObjPtr<ParticleExtraInfoMap>().registerInDataStore();
    DataStore::Instance().setInitializeActive(false);
    Particle p({ 0.1, -0.4, 0.8, 2.0 }, 11);
    const Manager::Var* var = Manager::Instance().getVariable("particleCached(px)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.1);
    EXPECT_TRUE(p.hasExtraInfo("__px"));
    EXPECT_FLOAT_EQ(p.getExtraInfo("__px"), 0.1);
    p.addExtraInfo("__py", -0.5); // NOT -0.4 because we want to see if the cache is used instead of py!
    var = Manager::Instance().getVariable("particleCached(py)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), -0.5);
  }

  TEST_F(MetaVariableTest, basicMathTest)
  {
    Particle p({ 0.1, -0.4, 0.8, 2.0 }, 411);

    const Manager::Var* var = Manager::Instance().getVariable("abs(py)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.4);

    var = Manager::Instance().getVariable("min(E, pz)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.8);

    var = Manager::Instance().getVariable("max(E, pz)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 2.0);

    // Test if min and max have correct behavior with bool variables
    var = Manager::Instance().getVariable("min(passesCut(E > 1), passesCut(pz > 1))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.0);

    var = Manager::Instance().getVariable("max(passesCut(E > 1), passesCut(pz > 1))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.0);

    var = Manager::Instance().getVariable("log10(px)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), -1.0);

    // sin 30 = 0.5
    var = Manager::Instance().getVariable("sin(0.5235987755983)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.5);

    // sin 90 = 1
    var = Manager::Instance().getVariable("sin(1.5707963267948966)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.0);

    // asin 1 = 90
    var = Manager::Instance().getVariable("asin(1.0)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.5707963267948966);

    // cos 60 = 0.5
    var = Manager::Instance().getVariable("cos(1.0471975511965976)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.5);

    // acos 0 = 90
    var = Manager::Instance().getVariable("acos(0)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.5707963267948966);

    // atan2(1, 1) = 45 degrees = pi/4
    var = Manager::Instance().getVariable("atan2(py, px)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), -1.3258176636684826);

    // atan2(1, 0) = 90 degrees = pi/2
    var = Manager::Instance().getVariable("atan2(pz, px)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.4464413322481353);

  }

  TEST_F(MetaVariableTest, formula)
  {
    // see also unit tests in framework/formula_parser.cc
    //
    // keep particle-based tests here, and operator precedence tests (etc) in
    // framework with the parser itself

    Particle p({ 0.1, -0.4, 0.8, 2.0 }, -411);

    const Manager::Var* var = Manager::Instance().getVariable("formula(px + py)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), -0.3);

    var = Manager::Instance().getVariable("formula(px - py)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.5);

    var = Manager::Instance().getVariable("formula(px * py)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), -0.04);

    var = Manager::Instance().getVariable("formula(py / px)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), -4.0);

    var = Manager::Instance().getVariable("formula(px ^ E)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.01);

    var = Manager::Instance().getVariable("formula(px * py + pz)");
    ASSERT_NE(var, nullptr);
    EXPECT_NEAR(std::get<double>(var->function(&p)), 0.76, 1e-6);

    var = Manager::Instance().getVariable("formula(pz + px * py)");
    ASSERT_NE(var, nullptr);
    EXPECT_NEAR(std::get<double>(var->function(&p)), 0.76, 1e-6);

    var = Manager::Instance().getVariable("formula(pt)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.41231057);
    double pt = std::get<double>(var->function(&p));

    var = Manager::Instance().getVariable("formula((px**2 + py**2)**(1/2))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), pt);

    var = Manager::Instance().getVariable("formula(charge)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), -1.0);

    var = Manager::Instance().getVariable("formula(charge**2)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.0);

    var = Manager::Instance().getVariable("formula(charge^2)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.0);

    var = Manager::Instance().getVariable("formula(PDG * charge)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 411.0);

    var = Manager::Instance().getVariable("formula(PDG**2 * charge)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), -168921.0);

    var = Manager::Instance().getVariable("formula(10.58 - (px + py + pz - E)**2)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 8.33);

    var = Manager::Instance().getVariable("formula(-10.58 + (px + py + pz - E)**2)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), -8.33);

    var = Manager::Instance().getVariable("formula(-1.0 * PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 411);
  }

  TEST_F(MetaVariableTest, passesCut)
  {
    Particle p({ 0.1, -0.4, 0.8, 2.0 }, 411);
    Particle p2({ 0.1, -0.4, 0.8, 4.0 }, 411);

    const Manager::Var* var = Manager::Instance().getVariable("passesCut(E < 3)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::get<bool>(var->function(&p)));
    EXPECT_FALSE(std::get<bool>(var->function(&p2)));
    // EXPECT_TRUE(std::isnan(std::get<double>(var->function(nullptr)))); // Check that particle is present has been removed to allow change to bool as return type

  }

  TEST_F(MetaVariableTest, unmask)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles;
    StoreArray<Particle> particles;
    particles.registerRelationTo(mcParticles);
    StoreObjPtr<ParticleExtraInfoMap>().registerInDataStore();
    DataStore::Instance().setInitializeActive(false);

    // Create MC graph for B -> (muon -> electron + muon_neutrino) + anti_muon_neutrino
    MCParticleGraph mcGraph;

    MCParticleGraph::GraphParticle& graphParticleGrandMother = mcGraph.addParticle();

    MCParticleGraph::GraphParticle& graphParticleMother = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleAunt = mcGraph.addParticle();

    MCParticleGraph::GraphParticle& graphParticleDaughter1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleDaughter2 = mcGraph.addParticle();

    graphParticleGrandMother.setPDG(-521);
    graphParticleMother.setPDG(Const::muon.getPDGCode());
    graphParticleAunt.setPDG(-14);
    graphParticleDaughter1.setPDG(Const::electron.getPDGCode());
    graphParticleDaughter2.setPDG(14);

    graphParticleMother.comesFrom(graphParticleGrandMother);
    graphParticleAunt.comesFrom(graphParticleGrandMother);
    graphParticleDaughter1.comesFrom(graphParticleMother);
    graphParticleDaughter2.comesFrom(graphParticleMother);
    mcGraph.generateList();


    // Get MC Particles from StoreArray
    auto* mcGrandMother = mcParticles[0];
    mcGrandMother->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcMother = mcParticles[1];
    mcMother->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcAunt = mcParticles[2];
    mcAunt->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcDaughter1 = mcParticles[3];
    mcDaughter1->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcDaughter2 = mcParticles[4];
    mcDaughter2->setStatus(MCParticle::c_PrimaryParticle);

    auto* pGrandMother = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), -521);
    pGrandMother->addRelationTo(mcGrandMother);

    auto* pMother = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 13);
    pMother->addRelationTo(mcMother);


    pMother->writeExtraInfo("mcErrors", 8);
    pGrandMother->writeExtraInfo("mcErrors", 8 | 16);
    const Manager::Var* var1 = Manager::Instance().getVariable("unmask(mcErrors, 8)");
    const Manager::Var* var2 = Manager::Instance().getVariable("unmask(mcErrors, 8, 16, 32, 64)");
    ASSERT_NE(var1, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var1->function(pMother)), 0);
    EXPECT_FLOAT_EQ(std::get<double>(var1->function(pGrandMother)), 16);
    ASSERT_NE(var2, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var2->function(pMother)), 0);
    EXPECT_FLOAT_EQ(std::get<double>(var2->function(pGrandMother)), 0);


    pMother->writeExtraInfo("mcErrors", 8 | 128);
    pGrandMother->writeExtraInfo("mcErrors", 8 | 16 | 512);
    ASSERT_NE(var1, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var1->function(pMother)), 128);
    EXPECT_FLOAT_EQ(std::get<double>(var1->function(pGrandMother)), 16 | 512);
    ASSERT_NE(var2, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var2->function(pMother)), 128);
    EXPECT_FLOAT_EQ(std::get<double>(var2->function(pGrandMother)), 512);

    // unmask variable needs at least two arguments
    EXPECT_B2FATAL(Manager::Instance().getVariable("unmask(mcErrors)"));

    // all but the first argument have to be integers
    EXPECT_B2FATAL(Manager::Instance().getVariable("unmask(mcErrors, NOTINT)"));
  }

  TEST_F(MetaVariableTest, conditionalVariableSelector)
  {
    Particle p({ 0.1, -0.4, 0.8, 2.0 }, 411);

    const Manager::Var* var = Manager::Instance().getVariable("conditionalVariableSelector(E>1, px, py)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.1);

    var = Manager::Instance().getVariable("conditionalVariableSelector(E<1, px, py)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), -0.4);

  }

  TEST_F(MetaVariableTest, nCleanedTracks)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<TrackFitResult> track_fit_results;
    StoreArray<Track> tracks;
    track_fit_results.registerInDataStore();
    tracks.registerInDataStore();
    DataStore::Instance().setInitializeActive(false);

    Particle p({ 0.1, -0.4, 0.8, 2.0 }, 11);
    Particle p2({ 0.1, -0.4, 0.8, 4.0 }, 11);

    track_fit_results.appendNew(ROOT::Math::XYZVector(0.1, 0.1, 0.1), ROOT::Math::XYZVector(0.1, 0.0, 0.0),
                                TMatrixDSym(6), 1, Const::pion, 0.01, 1.5, 0, 0, 0);
    track_fit_results.appendNew(ROOT::Math::XYZVector(0.1, 0.1, 0.1), ROOT::Math::XYZVector(0.15, 0.0, 0.0),
                                TMatrixDSym(6), 1, Const::pion, 0.01, 1.5, 0, 0, 0);
    track_fit_results.appendNew(ROOT::Math::XYZVector(0.1, 0.1, 0.1), ROOT::Math::XYZVector(0.4, 0.0, 0.0),
                                TMatrixDSym(6), 1, Const::pion, 0.01, 1.5, 0, 0, 0);
    track_fit_results.appendNew(ROOT::Math::XYZVector(0.1, 0.1, 0.1), ROOT::Math::XYZVector(0.6, 0.0, 0.0),
                                TMatrixDSym(6), 1, Const::pion, 0.01, 1.5, 0, 0, 0);

    tracks.appendNew()->setTrackFitResultIndex(Const::pion, 0);
    tracks.appendNew()->setTrackFitResultIndex(Const::pion, 1);
    tracks.appendNew()->setTrackFitResultIndex(Const::pion, 2);
    tracks.appendNew()->setTrackFitResultIndex(Const::pion, 3);

    const Manager::Var* var1 = Manager::Instance().getVariable("nCleanedTracks(p > 0.5)");
    EXPECT_FLOAT_EQ(std::get<int>(var1->function(nullptr)), 1);

    const Manager::Var* var2 = Manager::Instance().getVariable("nCleanedTracks(p > 0.2)");
    EXPECT_FLOAT_EQ(std::get<int>(var2->function(nullptr)), 2);

    const Manager::Var* var3 = Manager::Instance().getVariable("nCleanedTracks()");
    EXPECT_FLOAT_EQ(std::get<int>(var3->function(nullptr)), 4);


  }

  TEST_F(MetaVariableTest, NumberOfMCParticlesInEvent)
  {
    Particle p({ 0.1, -0.4, 0.8, 2.0 }, 11);
    Particle p2({ 0.1, -0.4, 0.8, 4.0 }, 11);

    StoreArray<MCParticle> mcParticles;
    auto* mcParticle = mcParticles.appendNew();
    mcParticle->setPDG(Const::electron.getPDGCode());
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    mcParticle = mcParticles.appendNew();
    mcParticle->setPDG(Const::photon.getPDGCode());
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    mcParticle = mcParticles.appendNew();
    mcParticle->setPDG(-Const::electron.getPDGCode());
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    mcParticle = mcParticles.appendNew();
    mcParticle->setPDG(Const::electron.getPDGCode());


    const Manager::Var* var = Manager::Instance().getVariable("NumberOfMCParticlesInEvent(11)");
    ASSERT_NE(var, nullptr);
    EXPECT_EQ(std::get<int>(var->function(nullptr)), 2);

  }

  TEST_F(MetaVariableTest, daughterInvM)
  {
    PxPyPzEVector momentum;
    const int nDaughters = 6;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(2, 2, 2, 4.0), (i % 2) ? 213 : -213);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("daughterInvM(6,5)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));

    var = Manager::Instance().getVariable("daughterInvM(0, 1)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 4.0);

    var = Manager::Instance().getVariable("daughterInvM(0, 1, 2)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 6.0);
  }

  TEST_F(MetaVariableTest, daughter)
  {
    PxPyPzEVector momentum;
    const int nDaughters = 6;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(i * 1.0, 1, 1, 1), (i % 2) ? 211 : -211);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("daughter(6, px)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));

    var = Manager::Instance().getVariable("daughter(0, px)");
    ASSERT_NE(var, nullptr);
    EXPECT_NEAR(std::get<double>(var->function(p)), 0.0, 1e-6);

    var = Manager::Instance().getVariable("daughter(1, px)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 1.0);

    var = Manager::Instance().getVariable("daughter(2, px)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 2.0);
  }

  TEST_F(MetaVariableTest, mcDaughter)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles;
    StoreArray<Particle> particles;
    particles.registerRelationTo(mcParticles);
    DataStore::Instance().setInitializeActive(false);

    // Create MC graph for B -> (muon -> electron + muon_neutrino) + anti_muon_neutrino
    MCParticleGraph mcGraph;

    MCParticleGraph::GraphParticle& graphParticleGrandMother = mcGraph.addParticle();

    MCParticleGraph::GraphParticle& graphParticleMother = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleAunt = mcGraph.addParticle();

    MCParticleGraph::GraphParticle& graphParticleDaughter1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleDaughter2 = mcGraph.addParticle();

    graphParticleGrandMother.setPDG(-521);
    graphParticleMother.setPDG(Const::muon.getPDGCode());
    graphParticleAunt.setPDG(-14);
    graphParticleDaughter1.setPDG(Const::electron.getPDGCode());
    graphParticleDaughter2.setPDG(14);

    graphParticleMother.comesFrom(graphParticleGrandMother);
    graphParticleAunt.comesFrom(graphParticleGrandMother);
    graphParticleDaughter1.comesFrom(graphParticleMother);
    graphParticleDaughter2.comesFrom(graphParticleMother);
    mcGraph.generateList();

    // Get MC Particles from StoreArray
    auto* mcGrandMother = mcParticles[0];
    mcGrandMother->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcMother = mcParticles[1];
    mcMother->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcAunt = mcParticles[2];
    mcAunt->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcDaughter1 = mcParticles[3];
    mcDaughter1->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcDaughter2 = mcParticles[4];
    mcDaughter2->setStatus(MCParticle::c_PrimaryParticle);

    auto* pGrandMother = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), -521);
    pGrandMother->addRelationTo(mcGrandMother);

    auto* pMother = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 13);
    pMother->addRelationTo(mcMother);

    // Test for particle that has no MC match
    auto* p_noMC = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 13);

    // Test for particle that has MC match, but MC match has no daughter
    auto* p_noDaughter = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    p_noDaughter->addRelationTo(mcDaughter1);

    const Manager::Var* var = Manager::Instance().getVariable("mcDaughter(0, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(pGrandMother)), 13);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(pMother)), 11);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p_noMC))));
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p_noDaughter))));
    var = Manager::Instance().getVariable("mcDaughter(1, PDG)");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(pGrandMother)), -14);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(pMother)), 14);
    // Test last daughter
    var = Manager::Instance().getVariable("mcDaughter(nMCDaughters-1, PDG)");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(pGrandMother)), -14);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(pMother)), 14);
    // Test for particle where mc daughter index is out of range of mc daughters
    var = Manager::Instance().getVariable("mcDaughter(2, PDG)");
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(pGrandMother))));
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(pMother))));
    // Test nested application of mcDaughter
    var = Manager::Instance().getVariable("mcDaughter(0, mcDaughter(0, PDG))");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(pGrandMother)), 11);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(pMother))));
    var = Manager::Instance().getVariable("mcDaughter(0, mcDaughter(1, PDG))");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(pGrandMother)), 14);
    var = Manager::Instance().getVariable("mcDaughter(0, mcDaughter(2, PDG))");
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(pGrandMother))));
    var = Manager::Instance().getVariable("mcDaughter(1, mcDaughter(0, PDG))");
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(pGrandMother))));
  }

  TEST_F(MetaVariableTest, mcMother)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles;
    StoreArray<Particle> particles;
    particles.registerRelationTo(mcParticles);
    DataStore::Instance().setInitializeActive(false);

    // Create MC graph for B -> (muon -> electron + muon_neutrino) + anti_muon_neutrino
    MCParticleGraph mcGraph;

    MCParticleGraph::GraphParticle& graphParticleGrandMother = mcGraph.addParticle();

    MCParticleGraph::GraphParticle& graphParticleMother = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleAunt = mcGraph.addParticle();

    MCParticleGraph::GraphParticle& graphParticleDaughter1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleDaughter2 = mcGraph.addParticle();

    graphParticleGrandMother.setPDG(-521);
    graphParticleMother.setPDG(Const::muon.getPDGCode());
    graphParticleAunt.setPDG(-14);
    graphParticleDaughter1.setPDG(Const::electron.getPDGCode());
    graphParticleDaughter2.setPDG(14);

    graphParticleMother.comesFrom(graphParticleGrandMother);
    graphParticleAunt.comesFrom(graphParticleGrandMother);
    graphParticleDaughter1.comesFrom(graphParticleMother);
    graphParticleDaughter2.comesFrom(graphParticleMother);

    mcGraph.generateList();

    // Get MC Particles from StoreArray
    auto* mcGrandMother = mcParticles[0];
    mcGrandMother->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcMother = mcParticles[1];
    mcMother->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcAunt = mcParticles[2];
    mcAunt->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcDaughter1 = mcParticles[3];
    mcDaughter1->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcDaughter2 = mcParticles[4];
    mcDaughter2->setStatus(MCParticle::c_PrimaryParticle);

    auto* p1 = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    p1->addRelationTo(mcDaughter1);

    auto* p2 = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 14);
    p2->addRelationTo(mcDaughter2);

    auto* pMother = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 13);
    pMother->addRelationTo(mcMother);

    // For test of particle that has no MC match
    auto* p_noMC = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);

    // For test of particle that has MC match, but MC match has no mother
    auto* p_noMother = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), -521);
    p_noMother->addRelationTo(mcGrandMother);

    const Manager::Var* var = Manager::Instance().getVariable("mcMother(PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), 13);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p2)), 13);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(pMother)), -521);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p_noMC))));
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p_noMother))));

    // Test if nested calls of mcMother work correctly
    var = Manager::Instance().getVariable("mcMother(mcMother(PDG))");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), -521);
  }

  TEST_F(MetaVariableTest, genParticle)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles;
    StoreArray<Particle> particles;
    particles.registerRelationTo(mcParticles);
    StoreArray<Particle>("tempParticles").registerInDataStore();
    StoreArray<Particle>("tempParticles").registerRelationTo(mcParticles);
    DataStore::Instance().setInitializeActive(false);

    // Create MC graph for Upsilon(4S) -> (B^- -> electron + anti_electron_neutrino) + B^+
    MCParticleGraph mcGraph;

    MCParticleGraph::GraphParticle& graphParticleGrandMother = mcGraph.addParticle();

    MCParticleGraph::GraphParticle& graphParticleMother = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleAunt = mcGraph.addParticle();

    MCParticleGraph::GraphParticle& graphParticleDaughter1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleDaughter2 = mcGraph.addParticle();

    graphParticleGrandMother.setPDG(300553);
    graphParticleMother.setPDG(-521);
    graphParticleAunt.setPDG(521);
    graphParticleDaughter1.setPDG(Const::electron.getPDGCode());
    graphParticleDaughter2.setPDG(-12);

    graphParticleGrandMother.setMomentum(0.0, 0.0, 0.4);
    graphParticleMother.setMomentum(1.1, 1.3, 1.5);

    graphParticleMother.comesFrom(graphParticleGrandMother);
    graphParticleAunt.comesFrom(graphParticleGrandMother);
    graphParticleDaughter1.comesFrom(graphParticleMother);
    graphParticleDaughter2.comesFrom(graphParticleMother);

    mcGraph.generateList();

    // Get MC Particles from StoreArray
    auto* mcGrandMother = mcParticles[0];
    mcGrandMother->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcMother = mcParticles[1];
    mcMother->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcAunt = mcParticles[2];
    mcAunt->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcDaughter1 = mcParticles[3];
    mcDaughter1->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcDaughter2 = mcParticles[4];
    mcDaughter2->setStatus(MCParticle::c_PrimaryParticle);

    auto* p1 = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    p1->addRelationTo(mcDaughter1);

    // For test of particle that has no MC match
    auto* p_noMC = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 211);

    const Manager::Var* var = Manager::Instance().getVariable("genParticle(0, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), 300553);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p_noMC)), 300553);

    var = Manager::Instance().getVariable("genParticle(0, matchedMC(pz))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), 0.4);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p_noMC)), 0.4);

    var = Manager::Instance().getVariable("genParticle(0, mcDaughter(0, PDG))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), -521);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p_noMC)), -521);

    var = Manager::Instance().getVariable("genParticle(0, mcDaughter(0, matchedMC(px)))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), 1.1);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p_noMC)), 1.1);

    var = Manager::Instance().getVariable("genParticle(1, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), -521);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p_noMC)), -521);

    var = Manager::Instance().getVariable("genParticle(4, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), -12);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p_noMC)), -12);

    var = Manager::Instance().getVariable("genParticle(5, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p1))));
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p_noMC))));
  }

  TEST_F(MetaVariableTest, genUpsilon4S)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles;
    StoreArray<Particle> particles;
    particles.registerRelationTo(mcParticles);
    StoreArray<Particle>("tempParticles").registerInDataStore();
    StoreArray<Particle>("tempParticles").registerRelationTo(mcParticles);
    DataStore::Instance().setInitializeActive(false);

    // Create MC graph for Upsilon(4S) -> (B^- -> electron + anti_electron_neutrino) + B^+
    MCParticleGraph mcGraph;

    MCParticleGraph::GraphParticle& graphParticleGrandMother = mcGraph.addParticle();

    MCParticleGraph::GraphParticle& graphParticleMother = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleAunt = mcGraph.addParticle();

    MCParticleGraph::GraphParticle& graphParticleDaughter1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& graphParticleDaughter2 = mcGraph.addParticle();

    graphParticleGrandMother.setPDG(300553);
    graphParticleMother.setPDG(-521);
    graphParticleAunt.setPDG(521);
    graphParticleDaughter1.setPDG(Const::electron.getPDGCode());
    graphParticleDaughter2.setPDG(-12);

    graphParticleGrandMother.setMomentum(0.0, 0.0, 0.4);
    graphParticleMother.setMomentum(1.1, 1.3, 1.5);

    graphParticleMother.comesFrom(graphParticleGrandMother);
    graphParticleAunt.comesFrom(graphParticleGrandMother);
    graphParticleDaughter1.comesFrom(graphParticleMother);
    graphParticleDaughter2.comesFrom(graphParticleMother);

    mcGraph.generateList();

    // Get MC Particles from StoreArray
    auto* mcGrandMother = mcParticles[0];
    mcGrandMother->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcMother = mcParticles[1];
    mcMother->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcAunt = mcParticles[2];
    mcAunt->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcDaughter1 = mcParticles[3];
    mcDaughter1->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcDaughter2 = mcParticles[4];
    mcDaughter2->setStatus(MCParticle::c_PrimaryParticle);

    auto* p1 = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    p1->addRelationTo(mcDaughter1);

    // For test of particle that has no MC match
    auto* p_noMC = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 211);

    const Manager::Var* var = Manager::Instance().getVariable("genUpsilon4S(PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), 300553);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p_noMC)), 300553);

    var = Manager::Instance().getVariable("genUpsilon4S(matchedMC(pz))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), 0.4);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p_noMC)), 0.4);

    var = Manager::Instance().getVariable("genUpsilon4S(mcDaughter(0, PDG))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), -521);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p_noMC)), -521);

    var = Manager::Instance().getVariable("genUpsilon4S(mcDaughter(0, matchedMC(px)))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), 1.1);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p_noMC)), 1.1);

    /// Test for event without generator level Upsilon(4S)
    mcParticles.clear();
    particles.clear();
    MCParticleGraph mcGraph2;

    MCParticleGraph::GraphParticle& graphParticle1 = mcGraph2.addParticle();
    MCParticleGraph::GraphParticle& graphParticle2 = mcGraph2.addParticle();

    graphParticle1.setPDG(Const::electron.getPDGCode());
    graphParticle2.setPDG(-Const::electron.getPDGCode());

    graphParticle1.setMomentum(1.1, 1.3, 1.4);
    graphParticle1.setMomentum(-1.1, -1.3, 1.4);

    mcGraph2.generateList();

    auto* mcP1 = mcParticles[0];
    mcP1->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcP2 = mcParticles[1];
    mcP2->setStatus(MCParticle::c_PrimaryParticle);

    auto* someParticle = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    someParticle->addRelationTo(mcP1);

    var = Manager::Instance().getVariable("genUpsilon4S(PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(someParticle))));
  }

  TEST_F(MetaVariableTest, daughterProductOf)
  {
    PxPyPzEVector momentum;
    const int nDaughters = 4;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(1, 1, 1, i * 1.0 + 2.0), (i % 2) ? 213 : -213);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("daughterProductOf(E)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 120.0);
  }

  TEST_F(MetaVariableTest, daughterSumOf)
  {
    PxPyPzEVector momentum;
    const int nDaughters = 4;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(1, 1, 1, i * 1.0 + 2.0), (i % 2) ? 213 : -213);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("daughterSumOf(E)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 14.0);
  }

  TEST_F(MetaVariableTest, daughterLowest)
  {
    PxPyPzEVector momentum;
    const int nDaughters = 4;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(1, 1, 1, i * 1.0 + 2.0), (i % 2) ? 213 : -213);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("daughterLowest(E)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 2.0);
  }

  TEST_F(MetaVariableTest, daughterHighest)
  {
    PxPyPzEVector momentum;
    const int nDaughters = 4;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(1, 1, 1, i * 1.0 + 1.0), (i % 2) ? 213 : -213);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("daughterHighest(E)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 4.0);
  }

  TEST_F(MetaVariableTest, daughterDiffOf)
  {
    PxPyPzEVector momentum;
    const int nDaughters = 4;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(-1, 1.0 - 2 * (i % 2), 1, i * 1.0 + 2.0), (i % 2) ? -11 : 211);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("daughterDiffOf(0, 1, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), -222);

    var = Manager::Instance().getVariable("daughterDiffOf(1, 0, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 222);

    var = Manager::Instance().getVariable("daughterDiffOf(0, 1, abs(PDG))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), -200);

    var = Manager::Instance().getVariable("daughterDiffOf(1, 1, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 0);

    var = Manager::Instance().getVariable("daughterDiffOf(1, 3, abs(PDG))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 0);

    var = Manager::Instance().getVariable("daughterDiffOf(0, 2, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 0);

    var = Manager::Instance().getVariable("daughterDiffOf(1, 0, phi)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), -1.5707964);

    var = Manager::Instance().getVariable("daughterDiffOf(1, 0, useCMSFrame(phi))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), -1.5004894);

    var = Manager::Instance().getVariable("daughterDiffOf(0, NOTINT, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));
  }


  TEST_F(MetaVariableTest, mcDaughterDiffOf)
  {
    DataStore::Instance().setInitializeActive(true);
    PxPyPzEVector momentum;
    const int nDaughters = 4;
    StoreArray<Particle> particles;
    StoreArray<MCParticle> mcParticles;
    particles.registerRelationTo(mcParticles);
    std::vector<int> daughterIndices;
    DataStore::Instance().setInitializeActive(false);

    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(1, 1, 1, i * 1.0 + 1.0), (i % 2) ? -11 : 211);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
      auto* mcParticle = mcParticles.appendNew();
      mcParticle->setPDG((i % 2) ? -Const::electron.getPDGCode() : Const::pion.getPDGCode());
      mcParticle->setStatus(MCParticle::c_PrimaryParticle);
      newDaughters->addRelationTo(mcParticle);
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("mcDaughterDiffOf(0, 1, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), -222);

    var = Manager::Instance().getVariable("mcDaughterDiffOf(1, 0, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 222);

    var = Manager::Instance().getVariable("mcDaughterDiffOf(0, 1, abs(PDG))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), -200);

    var = Manager::Instance().getVariable("mcDaughterDiffOf(1, 1, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 0);

    var = Manager::Instance().getVariable("mcDaughterDiffOf(1, 3, abs(PDG))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 0);

    var = Manager::Instance().getVariable("mcDaughterDiffOf(0, 2, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 0);

    var = Manager::Instance().getVariable("mcDaughterDiffOf(0, NOTINT, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));
  }



  TEST_F(MetaVariableTest, daughterClusterAngleInBetween)
  {
    // declare all the array we need
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices, daughterIndices_noclst;

    //proxy initialize where to declare the needed array
    DataStore::Instance().setInitializeActive(true);
    StoreArray<ECLCluster> eclclusters;
    eclclusters.registerInDataStore();
    particles.registerRelationTo(eclclusters);
    DataStore::Instance().setInitializeActive(false);

    // create two Lorentz vectors that are back to back in the CMS and boost them to the Lab frame
    const float px_CM = 2.;
    const float py_CM = 1.;
    const float pz_CM = 3.;
    float E_CM;
    E_CM = sqrt(pow(px_CM, 2) + pow(py_CM, 2) + pow(pz_CM, 2));
    PxPyPzEVector momentum, momentum_noclst;
    PxPyPzEVector dau0_4vec_CM(px_CM, py_CM, pz_CM, E_CM), dau1_4vec_CM(-px_CM, -py_CM, -pz_CM, E_CM);
    PxPyPzEVector dau0_4vec_Lab, dau1_4vec_Lab;
    dau0_4vec_Lab = PCmsLabTransform::cmsToLab(
                      dau0_4vec_CM); //why is everybody using the extended method when there are the functions that do all the steps for us?
    dau1_4vec_Lab = PCmsLabTransform::cmsToLab(dau1_4vec_CM);

    // add the two photons (now in the Lab frame) as the two daughters of some particle and create the latter
    Particle dau0_noclst(dau0_4vec_Lab, 22);
    momentum += dau0_noclst.get4Vector();
    const Particle* newDaughter0_noclst = particles.appendNew(dau0_noclst);
    daughterIndices_noclst.push_back(newDaughter0_noclst->getArrayIndex());
    Particle dau1_noclst(dau1_4vec_Lab, 22);
    momentum += dau1_noclst.get4Vector();
    const Particle* newDaughter1_noclst = particles.appendNew(dau1_noclst);
    daughterIndices_noclst.push_back(newDaughter1_noclst->getArrayIndex());
    const Particle* par_noclst = particles.appendNew(momentum, 111, Particle::c_Unflavored, daughterIndices_noclst);

    // grab variables
    const Manager::Var* var = Manager::Instance().getVariable("daughterClusterAngleInBetween(0, 1)");
    const Manager::Var* varCMS = Manager::Instance().getVariable("useCMSFrame(daughterClusterAngleInBetween(0, 1))");

    // when no relations are set between the particles and the eclClusters, nan is expected to be returned
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(par_noclst))));

    // set relations between particles and eclClusters
    ECLCluster* eclst0 = eclclusters.appendNew(ECLCluster());
    eclst0->setEnergy(dau0_4vec_Lab.E());
    eclst0->setHypothesis(ECLCluster::EHypothesisBit::c_nPhotons);
    eclst0->setClusterId(1);
    eclst0->setTheta(dau0_4vec_Lab.Theta());
    eclst0->setPhi(dau0_4vec_Lab.Phi());
    eclst0->setR(148.4);
    ECLCluster* eclst1 = eclclusters.appendNew(ECLCluster());
    eclst1->setEnergy(dau1_4vec_Lab.E());
    eclst1->setHypothesis(ECLCluster::EHypothesisBit::c_nPhotons);
    eclst1->setClusterId(2);
    eclst1->setTheta(dau1_4vec_Lab.Theta());
    eclst1->setPhi(dau1_4vec_Lab.Phi());
    eclst1->setR(148.5);

    const Particle* newDaughter0 = particles.appendNew(Particle(eclclusters[0]));
    daughterIndices.push_back(newDaughter0->getArrayIndex());
    const Particle* newDaughter1 = particles.appendNew(Particle(eclclusters[1]));
    daughterIndices.push_back(newDaughter1->getArrayIndex());

    const Particle* par = particles.appendNew(momentum, 111, Particle::c_Unflavored, daughterIndices);

    //now we expect non-nan results
    EXPECT_FLOAT_EQ(std::get<double>(var->function(par)), 2.8613892);
    EXPECT_FLOAT_EQ(std::get<double>(varCMS->function(par)), M_PI);
  }

  TEST_F(MetaVariableTest, grandDaughterDiffOfs)
  {
    // declare all the array we need
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices0_noclst, daughterIndices1_noclst, daughterIndices2_noclst;
    std::vector<int> daughterIndices0, daughterIndices1, daughterIndices2;

    //proxy initialize where to declare the needed array
    DataStore::Instance().setInitializeActive(true);
    StoreArray<ECLCluster> eclclusters;
    eclclusters.registerInDataStore();
    particles.registerRelationTo(eclclusters);
    DataStore::Instance().setInitializeActive(false);

    // create two Lorentz vectors
    const float px_0 = 2.;
    const float py_0 = 1.;
    const float pz_0 = 3.;
    const float px_1 = 1.5;
    const float py_1 = 1.5;
    const float pz_1 = 2.5;
    float E_0, E_1;
    E_0 = sqrt(pow(px_0, 2) + pow(py_0, 2) + pow(pz_0, 2));
    E_1 = sqrt(pow(px_1, 2) + pow(py_1, 2) + pow(pz_1, 2));
    PxPyPzEVector momentum_0, momentum_1, momentum;
    PxPyPzEVector dau0_4vec(px_0, py_0, pz_0, E_0), dau1_4vec(px_1, py_1, pz_1, E_1);

    // add the two photons as the two daughters of some particle and create the latter
    // Particle dau0_noclst(dau0_4vec, 22);
    // momentum += dau0_noclst.get4Vector();
    // Particle* newDaughter0_noclst = particles.appendNew(dau0_noclst);
    // daughterIndices_noclst.push_back(newDaughter0_noclst->getArrayIndex());
    // Particle dau1_noclst(dau1_4vec, 22);
    // momentum += dau1_noclst.get4Vector();
    // Particle* newDaughter1_noclst = particles.appendNew(dau1_noclst);
    // daughterIndices_noclst.push_back(newDaughter1_noclst->getArrayIndex());
    // const Particle* par_noclst = particles.appendNew(momentum, 111, Particle::c_Unflavored, daughterIndices_noclst);

    Particle dau0_noclst(dau0_4vec, 22);
    momentum_0 = dau0_4vec;
    const Particle* newDaughter0_noclst = particles.appendNew(dau0_noclst);
    daughterIndices0_noclst.push_back(newDaughter0_noclst->getArrayIndex());
    const Particle* par0_noclst = particles.appendNew(momentum_0, 111, Particle::c_Unflavored, daughterIndices0_noclst);
    Particle dau1_noclst(dau1_4vec, 22);
    momentum_1 = dau1_4vec;
    const Particle* newDaughter1_noclst = particles.appendNew(dau1_noclst);
    daughterIndices1_noclst.push_back(newDaughter1_noclst->getArrayIndex());
    const Particle* par1_noclst = particles.appendNew(momentum_1, 111, Particle::c_Unflavored, daughterIndices1_noclst);

    momentum = momentum_0 + momentum_1;
    daughterIndices2_noclst.push_back(par0_noclst->getArrayIndex());
    daughterIndices2_noclst.push_back(par1_noclst->getArrayIndex());
    const Particle* parGranny_noclst = particles.appendNew(momentum, 111, Particle::c_Unflavored, daughterIndices2_noclst);

    // grab variables
    const Manager::Var* var_Theta = Manager::Instance().getVariable("grandDaughterDiffOf(0,1,0,0,theta)");
    const Manager::Var* var_ClusterTheta = Manager::Instance().getVariable("grandDaughterDiffOf(0,1,0,0,clusterTheta)");
    const Manager::Var* var_E = Manager::Instance().getVariable("grandDaughterDiffOf(0,1,0,0,E)");
    const Manager::Var* var_ClusterE = Manager::Instance().getVariable("grandDaughterDiffOf(0,1,0,0,clusterE)");
    const Manager::Var* var_E_wrongIndexes = Manager::Instance().getVariable("grandDaughterDiffOf(0,1,2,3,E)");
    const Manager::Var* var_ClusterE_wrongIndexes = Manager::Instance().getVariable("grandDaughterDiffOf(0,1,2,3,clusterE)");

    const Manager::Var* var_ClusterPhi = Manager::Instance().getVariable("grandDaughterDiffOf(0,1,0,0,clusterPhi)");
    const Manager::Var* var_Phi = Manager::Instance().getVariable("grandDaughterDiffOf(0,1,0,0,phi)");
    const Manager::Var* var_ClusterPhi_wrongIndexes = Manager::Instance().getVariable("grandDaughterDiffOf(0,1,2,3,clusterPhi)");
    const Manager::Var* var_Phi_wrongIndexes = Manager::Instance().getVariable("grandDaughterDiffOf(0,1,2,3,phi)");

    // when no relations are set between the particles and the eclClusters, nan is expected to be returned for the Cluster- vars
    // no problems are supposed to happen for non-Cluster- vars
    // also, we expect NaN when we pass wrong indexes
    ASSERT_NE(var_ClusterPhi, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var_ClusterPhi->function(parGranny_noclst))));
    EXPECT_TRUE(std::isnan(std::get<double>(var_ClusterTheta->function(parGranny_noclst))));
    EXPECT_TRUE(std::isnan(std::get<double>(var_ClusterE->function(parGranny_noclst))));
    EXPECT_FLOAT_EQ(std::get<double>(var_Phi->function(parGranny_noclst)), 0.32175055);
    EXPECT_FLOAT_EQ(std::get<double>(var_Theta->function(parGranny_noclst)), 0.06311664);
    EXPECT_FLOAT_EQ(std::get<double>(var_E->function(parGranny_noclst)), -0.46293807);
    EXPECT_TRUE(std::isnan(std::get<double>(var_ClusterPhi_wrongIndexes->function(parGranny_noclst))));
    EXPECT_TRUE(std::isnan(std::get<double>(var_Phi_wrongIndexes->function(parGranny_noclst))));
    EXPECT_TRUE(std::isnan(std::get<double>(var_ClusterE_wrongIndexes->function(parGranny_noclst))));
    EXPECT_TRUE(std::isnan(std::get<double>(var_E_wrongIndexes->function(parGranny_noclst))));

    // set relations between particles and eclClusters
    ECLCluster* eclst0 = eclclusters.appendNew(ECLCluster());
    eclst0->setEnergy(dau0_4vec.E());
    eclst0->setHypothesis(ECLCluster::EHypothesisBit::c_nPhotons);
    eclst0->setClusterId(1);
    eclst0->setTheta(dau0_4vec.Theta());
    eclst0->setPhi(dau0_4vec.Phi());
    eclst0->setR(148.4);
    ECLCluster* eclst1 = eclclusters.appendNew(ECLCluster());
    eclst1->setEnergy(dau1_4vec.E());
    eclst1->setHypothesis(ECLCluster::EHypothesisBit::c_nPhotons);
    eclst1->setClusterId(2);
    eclst1->setTheta(dau1_4vec.Theta());
    eclst1->setPhi(dau1_4vec.Phi());
    eclst1->setR(148.5);

    const Particle* newDaughter0 = particles.appendNew(Particle(eclclusters[0]));
    daughterIndices0.push_back(newDaughter0->getArrayIndex());
    const Particle* par0 = particles.appendNew(momentum_0, 111, Particle::c_Unflavored, daughterIndices0);

    const Particle* newDaughter1 = particles.appendNew(Particle(eclclusters[1]));
    daughterIndices1.push_back(newDaughter1->getArrayIndex());
    const Particle* par1 = particles.appendNew(momentum_1, 111, Particle::c_Unflavored, daughterIndices1);

    daughterIndices2.push_back(par0->getArrayIndex());
    daughterIndices2.push_back(par1->getArrayIndex());
    const Particle* parGranny = particles.appendNew(momentum, 111, Particle::c_Unflavored, daughterIndices2);
    //const Particle* par = particles.appendNew(momentum, 111, Particle::c_Unflavored, daughterIndices);

    //now we expect non-nan results
    EXPECT_FLOAT_EQ(std::get<double>(var_ClusterPhi->function(parGranny)), 0.32175055);
    EXPECT_FLOAT_EQ(std::get<double>(var_Phi->function(parGranny)), 0.32175055);
    EXPECT_FLOAT_EQ(std::get<double>(var_ClusterTheta->function(parGranny)), 0.06311664);
    EXPECT_FLOAT_EQ(std::get<double>(var_Theta->function(parGranny)), 0.06311664);
    EXPECT_FLOAT_EQ(std::get<double>(var_ClusterE->function(parGranny)), -0.46293831);
    EXPECT_FLOAT_EQ(std::get<double>(var_E->function(parGranny)), -0.46293831);
  }

  TEST_F(MetaVariableTest, daughterNormDiffOf)
  {
    PxPyPzEVector momentum;
    const int nDaughters = 4;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(1, 1, 1, i * 1.0 + 1.0), (i % 2) ? -11 : 211);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("daughterNormDiffOf(0, 1, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), -222 / 200.);

    var = Manager::Instance().getVariable("daughterNormDiffOf(1, 0, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 222 / 200.);

    var = Manager::Instance().getVariable("daughterNormDiffOf(0, 1, abs(PDG))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), -200 / 222.);

    var = Manager::Instance().getVariable("daughterNormDiffOf(1, 1, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), -0 / 22.);

    var = Manager::Instance().getVariable("daughterNormDiffOf(1, 3, abs(PDG))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 0 / 22.);

    var = Manager::Instance().getVariable("daughterNormDiffOf(0, 2, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 0 / 422.);

  }

  TEST_F(MetaVariableTest, daughterMotherDiffOf)
  {
    PxPyPzEVector momentum;
    const int nDaughters = 4;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(1, 1, 1, i * 1.0 + 1.0), (i % 2) ? -11 : 211);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("daughterMotherDiffOf(1, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 422);

    var = Manager::Instance().getVariable("daughterMotherDiffOf(1, abs(PDG))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 400);

    var = Manager::Instance().getVariable("daughterMotherDiffOf(0, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 200);

  }

  TEST_F(MetaVariableTest, daughterMotherNormDiffOf)
  {
    PxPyPzEVector momentum;
    const int nDaughters = 4;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      Particle d(PxPyPzEVector(1, 1, 1, i * 1.0 + 1.0), (i % 2) ? -11 : 211);
      momentum += d.get4Vector();
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Unflavored, daughterIndices);

    const Manager::Var* var = Manager::Instance().getVariable("daughterMotherNormDiffOf(1, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 422 / 400.);

    var = Manager::Instance().getVariable("daughterMotherNormDiffOf(1, abs(PDG))");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 400 / 422.);

    var = Manager::Instance().getVariable("daughterMotherNormDiffOf(0, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 200 / 622.);

  }

  TEST_F(MetaVariableTest, constant)
  {

    const Manager::Var* var = Manager::Instance().getVariable("constant(1)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(nullptr)), 1.0);

    var = Manager::Instance().getVariable("constant(0)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(nullptr)), 0.0);

  }

  TEST_F(MetaVariableTest, abs)
  {
    Particle p({ 0.1, -0.4, 0.8, 2.0 }, 11);
    Particle p2({ -0.1, -0.4, 0.8, 4.0 }, -11);

    const Manager::Var* var = Manager::Instance().getVariable("abs(px)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 0.1);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p2)), 0.1);

  }

  TEST_F(MetaVariableTest, sin)
  {
    Particle p({ M_PI / 2.0, -0.4, 0.8, 1.0}, 11);
    Particle p2({ 0.0, -0.4, 0.8, 1.0 }, -11);

    const Manager::Var* var = Manager::Instance().getVariable("sin(px)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p)), 1.0);
    EXPECT_NEAR(std::get<double>(var->function(&p2)), 0.0, 1e-6);

  }

  TEST_F(MetaVariableTest, cos)
  {
    Particle p({ M_PI / 2.0, -0.4, 0.8, 1.0}, 11);
    Particle p2({ 0.0, -0.4, 0.8, 1.0 }, -11);

    const Manager::Var* var = Manager::Instance().getVariable("cos(px)");
    ASSERT_NE(var, nullptr);
    EXPECT_NEAR(std::get<double>(var->function(&p)), 0.0, 1e-6);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(&p2)), 1.0);

  }

  TEST_F(MetaVariableTest, NBDeltaIfMissingDeathTest)
  {
    //Variable got removed, test for absence
    EXPECT_B2FATAL(Manager::Instance().getVariable("NBDeltaIfMissing(TOP, 11)"));
    EXPECT_B2FATAL(Manager::Instance().getVariable("NBDeltaIfMissing(ARICH, 11)"));
  }

  TEST_F(MetaVariableTest, matchedMC)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles;
    StoreArray<Particle> particles;
    particles.registerRelationTo(mcParticles);
    StoreArray<Particle>("tempParticles").registerInDataStore();
    StoreArray<Particle>("tempParticles").registerRelationTo(mcParticles);
    DataStore::Instance().setInitializeActive(false);

    auto* mcParticle = mcParticles.appendNew();
    mcParticle->setPDG(Const::electron.getPDGCode());
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    auto* p1 = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    p1->addRelationTo(mcParticle);

    mcParticle = mcParticles.appendNew();
    mcParticle->setPDG(-Const::electron.getPDGCode());
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    auto* p2 = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    p2->addRelationTo(mcParticle);

    mcParticle = mcParticles.appendNew();
    mcParticle->setPDG(Const::photon.getPDGCode());
    mcParticle->setStatus(MCParticle::c_PrimaryParticle);
    auto* p3 = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 11);
    p3->addRelationTo(mcParticle);

    // Test if matchedMC also works for particle which already is an MCParticle.
    auto* p4 = particles.appendNew(mcParticle);

    const Manager::Var* var = Manager::Instance().getVariable("matchedMC(charge)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p1)), -1);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p2)), 1);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p3)), 0);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p4)), 0);
  }

  TEST_F(MetaVariableTest, countInList)
  {
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    StoreObjPtr<ParticleList> outputList("pList1");
    DataStore::Instance().setInitializeActive(true);
    outputList.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    outputList.create();
    outputList->initialize(22, "pList1");

    particles.appendNew(Particle({0.5, 0.4, 0.5, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 2));
    particles.appendNew(Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3));
    particles.appendNew(Particle({0.4, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4));
    particles.appendNew(Particle({0.5, 0.4, 0.8, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 5));
    particles.appendNew(Particle({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 6));

    outputList->addParticle(0, 22, Particle::c_Unflavored);
    outputList->addParticle(1, 22, Particle::c_Unflavored);
    outputList->addParticle(2, 22, Particle::c_Unflavored);
    outputList->addParticle(3, 22, Particle::c_Unflavored);
    outputList->addParticle(4, 22, Particle::c_Unflavored);

    const Manager::Var* var = Manager::Instance().getVariable("countInList(pList1, E < 0.85)");
    ASSERT_NE(var, nullptr);
    EXPECT_EQ(std::get<int>(var->function(nullptr)), 2);

    var = Manager::Instance().getVariable("countInList(pList1)");
    ASSERT_NE(var, nullptr);
    EXPECT_EQ(std::get<int>(var->function(nullptr)), 5);

    var = Manager::Instance().getVariable("countInList(pList1, E > 5)");
    ASSERT_NE(var, nullptr);
    EXPECT_EQ(std::get<int>(var->function(nullptr)), 0);

    var = Manager::Instance().getVariable("countInList(pList1, E < 5)");
    ASSERT_NE(var, nullptr);
    EXPECT_EQ(std::get<int>(var->function(nullptr)), 5);
  }

  TEST_F(MetaVariableTest, isInList)
  {
    // we need the particles StoreArray
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create a photon list for testing
    StoreObjPtr<ParticleList> gammalist("testGammaList");
    DataStore::Instance().setInitializeActive(true);
    gammalist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    gammalist.create();
    gammalist->initialize(22, "testGammaList");

    // mock up two photons
    Particle goingin({0.5, 0.4, 0.5, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 0);
    Particle notgoingin({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1);
    auto* inthelist = particles.appendNew(goingin);
    auto* notinthelist = particles.appendNew(notgoingin);

    // put the the zeroth one in the list the first on not in the list
    gammalist->addParticle(0, 22, Particle::c_Unflavored);

    // get the variables
    const Manager::Var* vnonsense = Manager::Instance().getVariable("isInList(NONEXISTANTLIST)");
    const Manager::Var* vsensible = Manager::Instance().getVariable("isInList(testGammaList)");

    // -
    EXPECT_B2FATAL(std::get<bool>(vnonsense->function(notinthelist)));
    EXPECT_TRUE(std::get<bool>(vsensible->function(inthelist)));
    EXPECT_FALSE(std::get<bool>(vsensible->function(notinthelist)));
  }

  /// Checks that particle list names with special characters parsed correctly in a cut.
  TEST_F(MetaVariableTest, cutIsInList)
  {
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create a photon list for testing
    const std::string listname {"wil/d(-+)'':l*"};

    StoreObjPtr<ParticleList> particlelist(listname);
    DataStore::Instance().setInitializeActive(true);
    particlelist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    particlelist.create();
    particlelist->initialize(22, listname);

    Particle goingin({0.5, 0.4, 0.5, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 0);
    Particle notgoingin({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1);
    auto* inthelist = particles.appendNew(goingin);
    auto* notinthelist = particles.appendNew(notgoingin);

    // put the the zeroth one in the list the first on not in the list
    particlelist->addParticle(0, 22, Particle::c_Unflavored);

    // use passesCut metavariable to check cut parsing of isInList particle list.
    const Manager::Var* nonexistlist = Manager::Instance().getVariable("passesCut(isInList(NONEXISTANTLIST))");
    const Manager::Var* existlist = Manager::Instance().getVariable("passesCut(isInList(" + listname + "))");

    EXPECT_B2FATAL(std::get<bool>(nonexistlist->function(inthelist)));
    EXPECT_FALSE(std::get<bool>(existlist->function(notinthelist)));
    EXPECT_TRUE(std::get<bool>(existlist->function(inthelist)));
  }

  TEST_F(MetaVariableTest, sourceObjectIsInList)
  {
    // datastore things
    DataStore::Instance().setInitializeActive(true);

    // needed to mock up
    StoreArray<ECLCluster> clusters;
    StoreArray<Particle> particles;
    StoreObjPtr<ParticleList> gammalist("testGammaList");

    clusters.registerInDataStore();
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;
    gammalist.registerInDataStore(flags);

    // end datastore things
    DataStore::Instance().setInitializeActive(false);

    // of course we have to create the list...
    gammalist.create();
    gammalist->initialize(22, "testGammaList");

    // mock up two clusters from the ECL let's say they both came from true Klongs
    // but one looked a little bit photon-like
    auto* cl0 = clusters.appendNew(ECLCluster());
    cl0->setEnergy(1.0);
    cl0->setHypothesis(ECLCluster::EHypothesisBit::c_nPhotons);
    cl0->addHypothesis(ECLCluster::EHypothesisBit::c_neutralHadron);
    cl0->setClusterId(0);
    auto* cl1 = clusters.appendNew(ECLCluster());
    cl1->setEnergy(1.0);
    cl1->setHypothesis(ECLCluster::EHypothesisBit::c_neutralHadron);
    cl1->setClusterId(1);

    // create particles from the clusters
    Particle myphoton(cl0, Const::photon);
    Particle iscopiedin(cl0, Const::Klong);
    Particle notcopiedin(cl1, Const::Klong);

    // add the particle created from cluster zero to the gamma list
    auto* myphoton_ = particles.appendNew(myphoton);
    gammalist->addParticle(myphoton_);

    auto* iscopied = particles.appendNew(iscopiedin); // a clone of this guy is now in the gamma list
    auto* notcopied = particles.appendNew(notcopiedin);

    // get the variables
    const Manager::Var* vnonsense = Manager::Instance().getVariable("sourceObjectIsInList(NONEXISTANTLIST)");
    const Manager::Var* vsensible = Manager::Instance().getVariable("sourceObjectIsInList(testGammaList)");

    // -
    EXPECT_B2FATAL(std::get<int>(vnonsense->function(iscopied)));
    EXPECT_EQ(std::get<int>(vsensible->function(iscopied)), 1);
    EXPECT_EQ(std::get<int>(vsensible->function(notcopied)), 0);

    // now mock up some other type particles
    Particle composite({0.5, 0.4, 0.5, 0.8}, 512, Particle::c_Unflavored, Particle::c_Composite, 0);
    Particle undefined({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1);
    auto* composite_ = particles.appendNew(undefined);
    auto* undefined_ = particles.appendNew(composite);
    EXPECT_EQ(std::get<int>(vsensible->function(composite_)), -1);
    EXPECT_EQ(std::get<int>(vsensible->function(undefined_)), -1);
  }

  TEST_F(MetaVariableTest, mcParticleIsInMCList)
  {
    // datastore things
    DataStore::Instance().setInitializeActive(true);

    // needed to mock up
    StoreArray<MCParticle> mcparticles;
    StoreArray<Particle> particles;
    StoreObjPtr<ParticleList> list("testList");
    StoreObjPtr<ParticleList> anotherlist("supplimentaryList");

    particles.registerRelationTo(mcparticles);
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;
    list.registerInDataStore(flags);
    anotherlist.registerInDataStore(flags);

    DataStore::Instance().setInitializeActive(false);
    // end datastore setup

    list.create();
    list->initialize(22, "testList");

    anotherlist.create();
    anotherlist->initialize(22, "supplimentaryList");

    // MCParticles
    auto* mcphoton = mcparticles.appendNew();
    mcphoton->setPDG(Const::photon.getPDGCode());
    mcphoton->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcelectron = mcparticles.appendNew();
    mcelectron->setPDG(Const::electron.getPDGCode());
    mcelectron->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcanotherelectron = mcparticles.appendNew();
    mcanotherelectron->setPDG(Const::photon.getPDGCode());
    mcanotherelectron->setStatus(MCParticle::c_PrimaryParticle);

    auto* mcyetanotherelectron = mcparticles.appendNew();
    mcyetanotherelectron->setPDG(Const::photon.getPDGCode());
    mcyetanotherelectron->setStatus(MCParticle::c_PrimaryParticle);

    // particles
    auto* photon = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 22);
    photon->addRelationTo(mcphoton);
    list->addParticle(photon);

    auto* electron = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 22);
    electron->addRelationTo(mcelectron);
    list->addParticle(electron);

    auto* other = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 22);
    other->addRelationTo(mcanotherelectron);

    auto* yetanotherelectron = particles.appendNew(PxPyPzEVector({ 0.0, -0.4, 0.8, 1.0}), 22);
    yetanotherelectron->addRelationTo(mcyetanotherelectron);
    anotherlist->addParticle(yetanotherelectron);
    // not in the list

    // get the variable
    const Manager::Var* vnonsense = Manager::Instance().getVariable("mcParticleIsInMCList(NONEXISTANTLIST)");
    const Manager::Var* vsensible = Manager::Instance().getVariable("mcParticleIsInMCList(testList)");

    // -
    EXPECT_B2FATAL(std::get<bool>(vnonsense->function(photon)));
    EXPECT_TRUE(std::get<bool>(vsensible->function(photon)));
    EXPECT_TRUE(std::get<bool>(vsensible->function(electron)));
    EXPECT_FALSE(std::get<bool>(vsensible->function(other)));
    EXPECT_FALSE(std::get<bool>(vsensible->function(yetanotherelectron)));

    // now mock up some other type particles
    Particle composite({0.5, 0.4, 0.5, 0.8}, 512, Particle::c_Unflavored, Particle::c_Composite, 0);
    Particle undefined({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1);
    auto* composite_ = particles.appendNew(undefined);
    auto* undefined_ = particles.appendNew(composite);
    EXPECT_FALSE(std::get<bool>(vsensible->function(composite_)));
    EXPECT_FALSE(std::get<bool>(vsensible->function(undefined_)));
  }

  TEST_F(MetaVariableTest, mostB2BAndClosestParticles)
  {
    /* Mock up an event with a "photon" and an "electron" which are nearly back to
     * back, and second "photon" which is close-ish to the "electron".
     *
     * Other test of non-existent / empty lists and variables also included.
     */

    // Connect gearbox for CMS variables
    Gearbox& gearbox = Gearbox::getInstance();
    gearbox.setBackends({std::string("file:")});
    gearbox.close();
    gearbox.open("geometry/Belle2.xml", false);

    // we need the particles StoreArray
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create a photon list for testing
    StoreObjPtr<ParticleList> gammalist("testGammaList");
    StoreObjPtr<ParticleList> emptylist("testEmptyList");
    DataStore::Instance().setInitializeActive(true);
    gammalist.registerInDataStore(flags);
    emptylist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    gammalist.create();
    gammalist->initialize(22, "testGammaList");
    emptylist.create();
    emptylist->initialize(22, "testEmptyList");

    // create some photons in an stdvector
    std::vector<Particle> gammavector = {
      Particle({ -1.0, -1.0, 0.8, 1.7},   // this should be the most b2b to our reference particle
      22, Particle::c_Unflavored, Particle::c_Undefined, 0),
      Particle({0.2, 0.7, 0.9, 3.4},      // should be the closest
      22, Particle::c_Unflavored, Particle::c_Undefined, 1),
    };
    // put the photons in the StoreArray
    for (const auto& g : gammavector)
      particles.appendNew(g);

    // put the photons in the test list
    for (size_t i = 0; i < gammavector.size(); i++)
      gammalist->addParticle(i, 22, Particle::c_Unflavored);

    // add the reference particle (electron) to the StoreArray
    const auto* electron = particles.appendNew(
                             Particle({1.0, 1.0, 0.5, 1.6},    // somewhere in the +ve quarter of the detector
                                      11, Particle::c_Unflavored, Particle::c_Undefined, 2) // needs to be incremented if we add to gamma vector
                           );

    {
      EXPECT_B2FATAL(Manager::Instance().getVariable("angleToClosestInList"));
      EXPECT_B2FATAL(Manager::Instance().getVariable("angleToClosestInList(A, B)"));

      const auto* nonexistent = Manager::Instance().getVariable("angleToClosestInList(NONEXISTANTLIST)");
      EXPECT_B2FATAL(std::get<double>(nonexistent->function(electron)));

      const auto* empty = Manager::Instance().getVariable("angleToClosestInList(testEmptyList)");
      EXPECT_TRUE(std::isnan(std::get<double>(empty->function(electron))));

      const auto* closest = Manager::Instance().getVariable("angleToClosestInList(testGammaList)");
      EXPECT_FLOAT_EQ(std::get<double>(closest->function(electron)), 0.68014491);

      const auto* closestCMS = Manager::Instance().getVariable("useCMSFrame(angleToClosestInList(testGammaList))");
      EXPECT_FLOAT_EQ(std::get<double>(closestCMS->function(electron)), 0.67901474);
    }

    {
      EXPECT_B2FATAL(Manager::Instance().getVariable("closestInList"));
      EXPECT_B2FATAL(Manager::Instance().getVariable("closestInList(A, B, C)"));

      const auto* nonexistent = Manager::Instance().getVariable("closestInList(NONEXISTANTLIST, E)");
      EXPECT_B2FATAL(std::get<double>(nonexistent->function(electron)));

      const auto* empty = Manager::Instance().getVariable("closestInList(testEmptyList, E)");
      EXPECT_TRUE(std::isnan(std::get<double>(empty->function(electron))));

      const auto* closest = Manager::Instance().getVariable("closestInList(testGammaList, E)");
      EXPECT_FLOAT_EQ(std::get<double>(closest->function(electron)), 3.4);

      const auto* closestCMS = Manager::Instance().getVariable("useCMSFrame(closestInList(testGammaList, E))");
      EXPECT_FLOAT_EQ(std::get<double>(closestCMS->function(electron)), 3.2732551); // the energy gets smeared because of boost

      const auto* closestCMSLabE = Manager::Instance().getVariable("useCMSFrame(closestInList(testGammaList, useLabFrame(E)))");
      EXPECT_FLOAT_EQ(std::get<double>(closestCMSLabE->function(electron)), 3.4); // aaand should be back to the lab frame value
    }

    {
      EXPECT_B2FATAL(Manager::Instance().getVariable("angleToMostB2BInList"));
      EXPECT_B2FATAL(Manager::Instance().getVariable("angleToMostB2BInList(A, B)"));

      const auto* nonexistent = Manager::Instance().getVariable("angleToMostB2BInList(NONEXISTANTLIST)");
      EXPECT_B2FATAL(std::get<double>(nonexistent->function(electron)));

      const auto* empty = Manager::Instance().getVariable("angleToMostB2BInList(testEmptyList)");
      EXPECT_TRUE(std::isnan(std::get<double>(empty->function(electron))));

      const auto* mostB2B = Manager::Instance().getVariable("angleToMostB2BInList(testGammaList)");
      EXPECT_FLOAT_EQ(std::get<double>(mostB2B->function(electron)), 2.2869499);

      const auto* mostB2BCMS = Manager::Instance().getVariable("useCMSFrame(angleToMostB2BInList(testGammaList))");
      EXPECT_FLOAT_EQ(std::get<double>(mostB2BCMS->function(electron)), 2.8312778);
    }

    {
      EXPECT_B2FATAL(Manager::Instance().getVariable("mostB2BInList"));
      EXPECT_B2FATAL(Manager::Instance().getVariable("mostB2BInList(A, B, C)"));

      const auto* nonexistent = Manager::Instance().getVariable("mostB2BInList(NONEXISTANTLIST, E)");
      EXPECT_B2FATAL(std::get<double>(nonexistent->function(electron)));

      const auto* empty = Manager::Instance().getVariable("mostB2BInList(testEmptyList, E)");
      EXPECT_TRUE(std::isnan(std::get<double>(empty->function(electron))));

      const auto* mostB2B = Manager::Instance().getVariable("mostB2BInList(testGammaList, E)");
      EXPECT_FLOAT_EQ(std::get<double>(mostB2B->function(electron)), 1.7);

      const auto* mostB2BCMS = Manager::Instance().getVariable("useCMSFrame(mostB2BInList(testGammaList, E))");
      EXPECT_FLOAT_EQ(std::get<double>(mostB2BCMS->function(electron)), 1.5848758); // the energy gets smeared because of boost

      const auto* mostB2BCMSLabE = Manager::Instance().getVariable("useCMSFrame(mostB2BInList(testGammaList, useLabFrame(E)))");
      EXPECT_FLOAT_EQ(std::get<double>(mostB2BCMSLabE->function(electron)), 1.7); // aaand should be back to the lab frame value
    }
  }

  TEST_F(MetaVariableTest, totalEnergyOfParticlesInList)
  {
    // we need the particles StoreArray
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create a photon list for testing
    StoreObjPtr<ParticleList> gammalist("testGammaList");
    DataStore::Instance().setInitializeActive(true);
    gammalist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    gammalist.create();
    gammalist->initialize(22, "testGammaList");

    // create some photons in an stdvector
    std::vector<Particle> gammavector = {
      Particle({0.5, 0.4, 0.4, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 0),
      Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1),
      Particle({0.4, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 2),
      Particle({0.5, 0.4, 0.8, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3),
      Particle({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4)
    };

    // put the photons in the StoreArray
    for (const auto& g : gammavector)
      particles.appendNew(g);

    // put the photons in the test list
    for (size_t i = 0; i < gammavector.size(); i++)
      gammalist->addParticle(i, 22, Particle::c_Unflavored);

    // get their total energy
    const Manager::Var* vnonsense = Manager::Instance().getVariable(
                                      "totalEnergyOfParticlesInList(NONEXISTANTLIST)");
    const Manager::Var* vsensible = Manager::Instance().getVariable(
                                      "totalEnergyOfParticlesInList(testGammaList)");

    // -
    EXPECT_B2FATAL(std::get<double>(vnonsense->function(nullptr)));
    EXPECT_FLOAT_EQ(std::get<double>(vsensible->function(nullptr)), 4.3);
  }
  TEST_F(MetaVariableTest, totalPxOfParticlesInList)
  {
    // we need the particles StoreArray
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create a photon list for testing
    StoreObjPtr<ParticleList> gammalist("testGammaList");
    DataStore::Instance().setInitializeActive(true);
    gammalist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    gammalist.create();
    gammalist->initialize(22, "testGammaList");

    // create some photons in an stdvector
    std::vector<Particle> gammavector = {
      Particle({0.5, 0.4, 0.5, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 0),
      Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1),
      Particle({0.4, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 2),
      Particle({0.5, 0.4, 0.8, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3),
      Particle({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4)
    };

    // put the photons in the StoreArray
    for (const auto& g : gammavector)
      particles.appendNew(g);

    // put the photons in the test list
    for (size_t i = 0; i < gammavector.size(); i++)
      gammalist->addParticle(i, 22, Particle::c_Unflavored);

    // get their total energy
    const Manager::Var* vnonsense = Manager::Instance().getVariable(
                                      "totalPxOfParticlesInList(NONEXISTANTLIST)");
    const Manager::Var* vsensible = Manager::Instance().getVariable(
                                      "totalPxOfParticlesInList(testGammaList)");

    // -
    EXPECT_B2FATAL(std::get<double>(vnonsense->function(nullptr)));
    EXPECT_FLOAT_EQ(std::get<double>(vsensible->function(nullptr)), 2.2);
  }
  TEST_F(MetaVariableTest, totalPyOfParticlesInList)
  {
    // we need the particles StoreArray
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create a photon list for testing
    StoreObjPtr<ParticleList> gammalist("testGammaList");
    DataStore::Instance().setInitializeActive(true);
    gammalist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    gammalist.create();
    gammalist->initialize(22, "testGammaList");

    // create some photons in an stdvector
    std::vector<Particle> gammavector = {
      Particle({0.5, 0.4, 0.5, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 0),
      Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1),
      Particle({0.4, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 2),
      Particle({0.5, 0.4, 0.8, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3),
      Particle({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4)
    };

    // put the photons in the StoreArray
    for (const auto& g : gammavector)
      particles.appendNew(g);

    // put the photons in the test list
    for (size_t i = 0; i < gammavector.size(); i++)
      gammalist->addParticle(i, 22, Particle::c_Unflavored);

    // get their total energy
    const Manager::Var* vnonsense = Manager::Instance().getVariable(
                                      "totalPyOfParticlesInList(NONEXISTANTLIST)");
    const Manager::Var* vsensible = Manager::Instance().getVariable(
                                      "totalPyOfParticlesInList(testGammaList)");

    // -
    EXPECT_B2FATAL(std::get<double>(vnonsense->function(nullptr)));
    EXPECT_FLOAT_EQ(std::get<double>(vsensible->function(nullptr)), 1.5);
  }
  TEST_F(MetaVariableTest, totalPzOfParticlesInList)
  {
    // we need the particles StoreArray
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create a photon list for testing
    StoreObjPtr<ParticleList> gammalist("testGammaList");
    DataStore::Instance().setInitializeActive(true);
    gammalist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    gammalist.create();
    gammalist->initialize(22, "testGammaList");

    // create some photons in an stdvector
    std::vector<Particle> gammavector = {
      Particle({0.5, 0.4, 0.5, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 0),
      Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1),
      Particle({0.4, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 2),
      Particle({0.5, 0.4, 0.8, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3),
      Particle({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4)
    };

    // put the photons in the StoreArray
    for (const auto& g : gammavector)
      particles.appendNew(g);

    // put the photons in the test list
    for (size_t i = 0; i < gammavector.size(); i++)
      gammalist->addParticle(i, 22, Particle::c_Unflavored);

    // get their total energy
    const Manager::Var* vnonsense = Manager::Instance().getVariable(
                                      "totalPzOfParticlesInList(NONEXISTANTLIST)");
    const Manager::Var* vsensible = Manager::Instance().getVariable(
                                      "totalPzOfParticlesInList(testGammaList)");

    // -
    EXPECT_B2FATAL(std::get<double>(vnonsense->function(nullptr)));
    EXPECT_FLOAT_EQ(std::get<double>(vsensible->function(nullptr)), 3.1);
  }
  TEST_F(MetaVariableTest, maxPtInList)
  {
    // we need the particles StoreArray
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create a photon list for testing
    StoreObjPtr<ParticleList> gammalist("testGammaList");
    DataStore::Instance().setInitializeActive(true);
    gammalist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    gammalist.create();
    gammalist->initialize(22, "testGammaList");

    // create some photons in an stdvector
    std::vector<Particle> gammavector = {
      Particle({0.5, 0.4, 0.5, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 0),
      Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1),
      Particle({0.4, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 2),
      Particle({0.5, 0.4, 0.8, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3),
      Particle({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4)
    };

    // put the photons in the StoreArray
    for (const auto& g : gammavector)
      particles.appendNew(g);

    // put the photons in the test list
    for (size_t i = 0; i < gammavector.size(); i++)
      gammalist->addParticle(i, 22, Particle::c_Unflavored);

    // get their total energy
    const Manager::Var* vnonsense = Manager::Instance().getVariable(
                                      "maxPtInList(NONEXISTANTLIST)");
    const Manager::Var* vsensible = Manager::Instance().getVariable(
                                      "maxPtInList(testGammaList)");

    // -
    EXPECT_B2FATAL(std::get<double>(vnonsense->function(nullptr)));
    EXPECT_FLOAT_EQ(std::get<double>(vsensible->function(nullptr)), sqrt(0.5 * 0.5 + 0.4 * 0.4));
  }


  TEST_F(MetaVariableTest, numberOfNonOverlappingParticles)
  {
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    StoreObjPtr<ParticleList> outputList("pList1");
    DataStore::Instance().setInitializeActive(true);
    outputList.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    outputList.create();
    outputList->initialize(22, "pList1");

    auto* p1 = particles.appendNew(Particle({0.5, 0.4, 0.5, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 2));
    auto* p2 = particles.appendNew(Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3));
    auto* p3 = particles.appendNew(Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4));

    outputList->addParticle(0, 22, Particle::c_Unflavored);
    outputList->addParticle(1, 22, Particle::c_Unflavored);

    const Manager::Var* var = Manager::Instance().getVariable("numberOfNonOverlappingParticles(pList1)");
    ASSERT_NE(var, nullptr);
    EXPECT_EQ(std::get<int>(var->function(p1)), 1);
    EXPECT_EQ(std::get<int>(var->function(p2)), 1);
    EXPECT_EQ(std::get<int>(var->function(p3)), 2);

  }

  TEST_F(MetaVariableTest, veto)
  {
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    const Particle* p = particles.appendNew(Particle({0.8, 0.8, 1.131370849898476039041351, 1.6}, 22,
                                                     Particle::c_Unflavored, Particle::c_Undefined, 1));

    StoreObjPtr<ParticleList> outputList("pList1");
    DataStore::Instance().setInitializeActive(true);
    outputList.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    outputList.create();
    outputList->initialize(22, "pList1");

    particles.appendNew(Particle({0.5, 0.4953406774856531014212777, 0.5609256753154148484773173, 0.9}, 22,
                                 Particle::c_Unflavored, Particle::c_Undefined, 2));         //m=0.135
    particles.appendNew(Particle({0.5, 0.2, 0.72111, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3));       //m=0.3582
    particles.appendNew(Particle({0.4, 0.2, 0.78102, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4));       //m=0.3908
    particles.appendNew(Particle({0.5, 0.4, 0.89443, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 5));       //m=0.2369
    particles.appendNew(Particle({0.3, 0.3, 0.42426, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 6));       //m=0.0036

    outputList->addParticle(1, 22, Particle::c_Unflavored);
    outputList->addParticle(2, 22, Particle::c_Unflavored);
    outputList->addParticle(3, 22, Particle::c_Unflavored);
    outputList->addParticle(4, 22, Particle::c_Unflavored);
    outputList->addParticle(5, 22, Particle::c_Unflavored);

    StoreObjPtr<ParticleList> outputList2("pList2");
    DataStore::Instance().setInitializeActive(true);
    outputList2.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    outputList2.create();
    outputList2->initialize(22, "pList2");

    particles.appendNew(Particle({0.5, -0.4, 0.63246, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 7));       //m=1.1353
    particles.appendNew(Particle({0.5, 0.2, 0.72111, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 8));        //m=0.3582
    particles.appendNew(Particle({0.4, 0.2, 0.78102, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 9));        //m=0.3908
    particles.appendNew(Particle({0.5, 0.4, 0.89443, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 10));       //m=0.2369
    particles.appendNew(Particle({0.3, 0.3, 0.42426, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 11));       //m=0.0036

    outputList2->addParticle(6, 22, Particle::c_Unflavored);
    outputList2->addParticle(7, 22, Particle::c_Unflavored);
    outputList2->addParticle(8, 22, Particle::c_Unflavored);
    outputList2->addParticle(9, 22, Particle::c_Unflavored);
    outputList2->addParticle(10, 22, Particle::c_Unflavored);

    const Manager::Var* var = Manager::Instance().getVariable("veto(pList1, 0.130 < M < 0.140, 22)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::get<bool>(var->function(p)));

    var = Manager::Instance().getVariable("veto(pList2, 0.130 < M < 0.140, 22)");
    ASSERT_NE(var, nullptr);
    EXPECT_FALSE(std::get<bool>(var->function(p)));

  }

  TEST_F(MetaVariableTest, averageValueInList)
  {
    // we need the particles StoreArray
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create a photon list for testing
    StoreObjPtr<ParticleList> gammalist("testGammaList");
    DataStore::Instance().setInitializeActive(true);
    gammalist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    gammalist.create();
    gammalist->initialize(22, "testGammaList");

    // create some photons in an stdvector
    std::vector<Particle> gammavector = {
      Particle({0.5, 0.4, 0.4, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 0),
      Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1),
      Particle({0.4, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 2),
      Particle({0.5, 0.4, 0.8, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3),
      Particle({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4)
    };

    // put the photons in the StoreArray
    for (const auto& g : gammavector)
      particles.appendNew(g);

    // put the photons in the test list
    for (size_t i = 0; i < gammavector.size(); i++)
      gammalist->addParticle(i, 22, Particle::c_Unflavored);

    // get the average px, py, pz, E of the gammas in the list
    const Manager::Var* vmeanpx = Manager::Instance().getVariable(
                                    "averageValueInList(testGammaList, px)");
    const Manager::Var* vmeanpy = Manager::Instance().getVariable(
                                    "averageValueInList(testGammaList, py)");
    const Manager::Var* vmeanpz = Manager::Instance().getVariable(
                                    "averageValueInList(testGammaList, pz)");
    const Manager::Var* vmeanE = Manager::Instance().getVariable(
                                   "averageValueInList(testGammaList, E)");

    EXPECT_FLOAT_EQ(std::get<double>(vmeanpx->function(nullptr)), 0.44);
    EXPECT_FLOAT_EQ(std::get<double>(vmeanpy->function(nullptr)), 0.3);
    EXPECT_FLOAT_EQ(std::get<double>(vmeanpz->function(nullptr)), 0.6);
    EXPECT_FLOAT_EQ(std::get<double>(vmeanE->function(nullptr)), 0.86);

    // wrong number of arguments (no variable provided)
    EXPECT_B2FATAL(Manager::Instance().getVariable("averageValueInList(testGammaList)"));

    // non-existing variable
    EXPECT_B2FATAL(Manager::Instance().getVariable("averageValueInList(testGammaList, NONEXISTANTVARIABLE)"));

    // non-existing list
    const Manager::Var* vnolist = Manager::Instance().getVariable(
                                    "averageValueInList(NONEXISTANTLIST, px)");

    EXPECT_B2FATAL(std::get<double>(vnolist->function(nullptr)));
  }

  TEST_F(MetaVariableTest, medianValueInList)
  {
    // we need the particles StoreArray
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create two photon lists for testing (one with odd and one with even number of particles)
    StoreObjPtr<ParticleList> oddgammalist("oddGammaList");
    DataStore::Instance().setInitializeActive(true);
    oddgammalist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    oddgammalist.create();
    oddgammalist->initialize(22, "oddGammaList");
    StoreObjPtr<ParticleList> evengammalist("evenGammaList");
    DataStore::Instance().setInitializeActive(true);
    evengammalist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    evengammalist.create();
    evengammalist->initialize(22, "evenGammaList");

    // create some photons in an stdvector
    std::vector<Particle> gammavector = {
      Particle({0.5, 0.4, 0.4, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 0),
      Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1),
      Particle({0.4, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 2),
      Particle({0.5, 0.4, 0.8, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3),
      Particle({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4)
    };

    // put the photons in the StoreArray
    for (const auto& g : gammavector)
      particles.appendNew(g);

    // put the photons in the test lists
    oddgammalist->addParticle(0, 22, Particle::c_Unflavored);
    for (size_t i = 1; i < gammavector.size(); i++) {
      oddgammalist->addParticle(i, 22, Particle::c_Unflavored);
      evengammalist->addParticle(i, 22, Particle::c_Unflavored);
    }

    // get the median px, py, pz, E of the gammas in the list with odd number of particles
    const Manager::Var* voddmedianpx = Manager::Instance().getVariable(
                                         "medianValueInList(oddGammaList, px)");
    const Manager::Var* voddmedianpy = Manager::Instance().getVariable(
                                         "medianValueInList(oddGammaList, py)");
    const Manager::Var* voddmedianpz = Manager::Instance().getVariable(
                                         "medianValueInList(oddGammaList, pz)");
    const Manager::Var* voddmedianE = Manager::Instance().getVariable(
                                        "medianValueInList(oddGammaList, E)");

    EXPECT_FLOAT_EQ(std::get<double>(voddmedianpx->function(nullptr)), 0.5);
    EXPECT_FLOAT_EQ(std::get<double>(voddmedianpy->function(nullptr)), 0.3);
    EXPECT_FLOAT_EQ(std::get<double>(voddmedianpz->function(nullptr)), 0.7);
    EXPECT_FLOAT_EQ(std::get<double>(voddmedianE->function(nullptr)), 0.9);

    // get the median px, py, pz, E of the gammas in the list with odd number of particles
    const Manager::Var* vevenmedianpx = Manager::Instance().getVariable(
                                          "medianValueInList(evenGammaList, px)");
    const Manager::Var* vevenmedianpy = Manager::Instance().getVariable(
                                          "medianValueInList(evenGammaList, py)");
    const Manager::Var* vevenmedianpz = Manager::Instance().getVariable(
                                          "medianValueInList(evenGammaList, pz)");
    const Manager::Var* vevenmedianE = Manager::Instance().getVariable(
                                         "medianValueInList(evenGammaList, E)");

    EXPECT_FLOAT_EQ(std::get<double>(vevenmedianpx->function(nullptr)), 0.45);
    EXPECT_FLOAT_EQ(std::get<double>(vevenmedianpy->function(nullptr)), 0.25);
    EXPECT_FLOAT_EQ(std::get<double>(vevenmedianpz->function(nullptr)), 0.7);
    EXPECT_FLOAT_EQ(std::get<double>(vevenmedianE->function(nullptr)), 0.9);

    // wrong number of arguments (no variable provided)
    EXPECT_B2FATAL(Manager::Instance().getVariable("medianValueInList(oddGammaList)"));

    // non-existing variable
    EXPECT_B2FATAL(Manager::Instance().getVariable("medianValueInList(oddGammaList, NONEXISTANTVARIABLE)"));

    // non-existing list
    const Manager::Var* vnolist = Manager::Instance().getVariable(
                                    "medianValueInList(NONEXISTANTLIST, px)");

    EXPECT_B2FATAL(std::get<double>(vnolist->function(nullptr)));
  }

  TEST_F(MetaVariableTest, productValueInList)
  {
    // we need the particles StoreArray
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create a photon list for testing
    StoreObjPtr<ParticleList> gammalist("testGammaList");
    DataStore::Instance().setInitializeActive(true);
    gammalist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    gammalist.create();
    gammalist->initialize(22, "testGammaList");

    // create some photons in an stdvector
    std::vector<Particle> gammavector = {
      Particle({0.5, 0.4, 0.4, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 0),
      Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1),
      Particle({0.4, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 2),
      Particle({0.5, 0.4, 0.8, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3),
      Particle({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4)
    };

    // put the photons in the StoreArray
    for (const auto& g : gammavector)
      particles.appendNew(g);

    // put the photons in the test list
    for (size_t i = 0; i < gammavector.size(); i++)
      gammalist->addParticle(i, 22, Particle::c_Unflavored);

    // get the product of the px, py, pz, E of the gammas in the list
    const Manager::Var* vproductpx = Manager::Instance().getVariable(
                                       "productValueInList(testGammaList, px)");
    const Manager::Var* vproductpy = Manager::Instance().getVariable(
                                       "productValueInList(testGammaList, py)");
    const Manager::Var* vproductpz = Manager::Instance().getVariable(
                                       "productValueInList(testGammaList, pz)");
    const Manager::Var* vproductE = Manager::Instance().getVariable(
                                      "productValueInList(testGammaList, E)");

    EXPECT_FLOAT_EQ(std::get<double>(vproductpx->function(nullptr)), 0.015);
    EXPECT_FLOAT_EQ(std::get<double>(vproductpy->function(nullptr)), 0.00192);
    EXPECT_FLOAT_EQ(std::get<double>(vproductpz->function(nullptr)), 0.06272);
    EXPECT_FLOAT_EQ(std::get<double>(vproductE->function(nullptr)), 0.42768);

    // wrong number of arguments (no variable provided)
    EXPECT_B2FATAL(Manager::Instance().getVariable("productValueInList(testGammaList)"));

    // non-existing variable
    EXPECT_B2FATAL(Manager::Instance().getVariable("productValueInList(testGammaList, NONEXISTANTVARIABLE)"));

    // non-existing list
    const Manager::Var* vnolist = Manager::Instance().getVariable(
                                    "productValueInList(NONEXISTANTLIST, px)");

    EXPECT_B2FATAL(std::get<double>(vnolist->function(nullptr)));
  }

  TEST_F(MetaVariableTest, sumValueInList)
  {
    // we need the particles StoreArray
    StoreArray<Particle> particles;
    DataStore::EStoreFlags flags = DataStore::c_DontWriteOut;

    // create a photon list for testing
    StoreObjPtr<ParticleList> gammalist("testGammaList");
    DataStore::Instance().setInitializeActive(true);
    gammalist.registerInDataStore(flags);
    DataStore::Instance().setInitializeActive(false);
    gammalist.create();
    gammalist->initialize(22, "testGammaList");

    // create some photons in an stdvector
    std::vector<Particle> gammavector = {
      Particle({0.5, 0.4, 0.4, 0.8}, 22, Particle::c_Unflavored, Particle::c_Undefined, 0),
      Particle({0.5, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 1),
      Particle({0.4, 0.2, 0.7, 0.9}, 22, Particle::c_Unflavored, Particle::c_Undefined, 2),
      Particle({0.5, 0.4, 0.8, 1.1}, 22, Particle::c_Unflavored, Particle::c_Undefined, 3),
      Particle({0.3, 0.3, 0.4, 0.6}, 22, Particle::c_Unflavored, Particle::c_Undefined, 4)
    };

    // put the photons in the StoreArray
    for (const auto& g : gammavector)
      particles.appendNew(g);

    // put the photons in the test list
    for (size_t i = 0; i < gammavector.size(); i++)
      gammalist->addParticle(i, 22, Particle::c_Unflavored);

    // get the summed px, py, pz, E of the gammas in the list
    const Manager::Var* vsumpx = Manager::Instance().getVariable(
                                   "sumValueInList(testGammaList, px)");
    const Manager::Var* vsumpy = Manager::Instance().getVariable(
                                   "sumValueInList(testGammaList, py)");
    const Manager::Var* vsumpz = Manager::Instance().getVariable(
                                   "sumValueInList(testGammaList, pz)");
    const Manager::Var* vsumE = Manager::Instance().getVariable(
                                  "sumValueInList(testGammaList, E)");

    EXPECT_FLOAT_EQ(std::get<double>(vsumpx->function(nullptr)), 2.2);
    EXPECT_FLOAT_EQ(std::get<double>(vsumpy->function(nullptr)), 1.5);
    EXPECT_FLOAT_EQ(std::get<double>(vsumpz->function(nullptr)), 3.0);
    EXPECT_FLOAT_EQ(std::get<double>(vsumE->function(nullptr)), 4.3);

    // wrong number of arguments (no variable provided)
    EXPECT_B2FATAL(Manager::Instance().getVariable("sumValueInList(testGammaList)"));

    // non-existing variable
    EXPECT_B2FATAL(Manager::Instance().getVariable("sumValueInList(testGammaList, NONEXISTANTVARIABLE)"));

    // non-existing list
    const Manager::Var* vnolist = Manager::Instance().getVariable(
                                    "sumValueInList(NONEXISTANTLIST, px)");

    EXPECT_B2FATAL(std::get<double>(vnolist->function(nullptr)));
  }

  TEST_F(MetaVariableTest, pValueCombination)
  {
    PxPyPzEVector momentum;
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    Particle KS(PxPyPzEVector(1.164, 1.55200, 0, 2), 310, Particle::c_Unflavored, Particle::c_Composite, 0);
    KS.setPValue(0.1);
    momentum += KS.get4Vector();
    const Particle* newDaughters = particles.appendNew(KS);
    daughterIndices.push_back(newDaughters->getArrayIndex());
    Particle Jpsi(PxPyPzEVector(-1, 1, 1, 3.548), 443, Particle::c_Unflavored, Particle::c_Composite, 1);
    Jpsi.setPValue(0.9);
    momentum += Jpsi.get4Vector();
    newDaughters = particles.appendNew(Jpsi);
    daughterIndices.push_back(newDaughters->getArrayIndex());
    Particle* B = particles.appendNew(momentum, 521, Particle::c_Flavored, daughterIndices);
    B->setPValue(0.5);

    const Manager::Var* singlePvalue = Manager::Instance().getVariable("pValueCombination(chiProb)");
    ASSERT_NE(singlePvalue, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(singlePvalue->function(B)), 0.5);

    const Manager::Var* twoPvalues = Manager::Instance().getVariable("pValueCombination(chiProb, daughter(0, chiProb))");
    ASSERT_NE(twoPvalues, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(twoPvalues->function(B)), 0.05 * (1 - log(0.05)));

    const Manager::Var* threePvalues =
      Manager::Instance().getVariable("pValueCombination(chiProb, daughter(0, chiProb), daughter(1, chiProb))");
    ASSERT_NE(threePvalues, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(threePvalues->function(B)), 0.045 * (1 - log(0.045) + 0.5 * log(0.045) * log(0.045)));

    // wrong number of arguments
    EXPECT_B2FATAL(Manager::Instance().getVariable("pValueCombination()"));

    // non-existing variable
    EXPECT_B2FATAL(Manager::Instance().getVariable("pValueCombination(chiProb, NONEXISTANTVARIABLE)"));
  }


  TEST_F(MetaVariableTest, daughterCombinationOneGeneration)
  {
    const int nDaughters = 5;
    PxPyPzEVector momentum(0, 0, 0, 0);
    StoreArray<Particle> particles;
    std::vector<int> daughterIndices;
    std::vector<PxPyPzEVector> daughterMomenta;

    for (int i = 0; i < nDaughters; i++) {
      PxPyPzEVector mom(1, i * 0.5, 1, i * 1.0 + 2.0);
      Particle d(mom, (i % 2) ? 111 : 113);
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices.push_back(newDaughters->getArrayIndex());
      daughterMomenta.push_back(mom);
      momentum = momentum + mom;
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Flavored, daughterIndices);

    // Test the invariant mass of several combinations
    const Manager::Var* var = Manager::Instance().getVariable("daughterCombination(M, 0,1,2)");
    double M_test = (daughterMomenta[0] + daughterMomenta[1] + daughterMomenta[2]).mag();
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), M_test);

    var = Manager::Instance().getVariable("daughterCombination(M, 0,4)");
    M_test = (daughterMomenta[0] + daughterMomenta[4]).mag();
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), M_test);


    // Try with a non-lorentz invariant quantity
    var = Manager::Instance().getVariable("daughterCombination(p, 1, 0, 4)");
    double p_test = (daughterMomenta[0] + daughterMomenta[1] + daughterMomenta[4]).P();
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), p_test);


    // errors and bad stuff
    EXPECT_B2FATAL(Manager::Instance().getVariable("daughterCombination(aVeryNonExistingVariableSillyName, 1, 0, 4)"));

    var = Manager::Instance().getVariable("daughterCombination(M, 1, 0, 100)");
    EXPECT_B2WARNING(std::get<double>(var->function(p)));
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));


    var = Manager::Instance().getVariable("daughterCombination(M, 1, -1)");
    EXPECT_B2WARNING(std::get<double>(var->function(p)));
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));


    var = Manager::Instance().getVariable("daughterCombination(M, 1, 0:1:0:0:1)");
    EXPECT_B2WARNING(std::get<double>(var->function(p)));
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));

  }


  TEST_F(MetaVariableTest, daughterCombinationTwoGenerations)
  {
    StoreArray<Particle> particles;

    // make a 1 -> 3 particle

    PxPyPzEVector momentum_1(0, 0, 0, 0);
    std::vector<PxPyPzEVector> daughterMomenta_1;
    std::vector<int> daughterIndices_1;

    for (int i = 0; i < 3; i++) {
      PxPyPzEVector mom(i * 0.2, 1, 1, i * 1.0 + 2.0);
      Particle d(mom, (i % 2) ? 111 : 113);
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices_1.push_back(newDaughters->getArrayIndex());
      daughterMomenta_1.push_back(mom);
      momentum_1 = momentum_1 + mom;
    }

    const Particle* compositeDau_1 = particles.appendNew(momentum_1, 411, Particle::c_Flavored, daughterIndices_1);


    // make a 1 -> 2 particle

    PxPyPzEVector momentum_2(0, 0, 0, 0);
    std::vector<PxPyPzEVector> daughterMomenta_2;
    std::vector<int> daughterIndices_2;

    for (int i = 0; i < 2; i++) {
      PxPyPzEVector mom(1, 1, i * 0.3, i * 1.0 + 2.0);
      Particle d(mom, (i % 2) ? 111 : 113);
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices_2.push_back(newDaughters->getArrayIndex());
      daughterMomenta_2.push_back(mom);
      momentum_2 = momentum_2 + mom;
    }

    const Particle* compositeDau_2 = particles.appendNew(momentum_2, 411, Particle::c_Flavored, daughterIndices_2);


    // make the composite particle
    std::vector<int> daughterIndices = {compositeDau_1->getArrayIndex(), compositeDau_2->getArrayIndex()};
    const Particle* p = particles.appendNew(momentum_2 + momentum_1, 111, Particle::c_Unflavored, daughterIndices);


    // Test the invariant mass of several combinations
    const Manager::Var* var = Manager::Instance().getVariable("daughterCombination(M, 0,1)");

    double M_test = (momentum_1 + momentum_2).mag();
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), M_test);

    // this should be the mass of the first daughter
    var = Manager::Instance().getVariable("daughterCombination(M, 0:0, 0:1, 0:2)");
    M_test = (momentum_1).mag();
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), M_test);

    // this should be a generic combinations
    var = Manager::Instance().getVariable("daughterCombination(M, 0:0, 0:1, 1:0)");
    M_test = (daughterMomenta_1[0] + daughterMomenta_1[1] + daughterMomenta_2[0]).mag();
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), M_test);

  }


  TEST_F(MetaVariableTest, useAlternativeDaughterHypothesis)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreObjPtr<ParticleExtraInfoMap>().registerInDataStore();
    DataStore::Instance().setInitializeActive(false);
    const int nDaughters = 5;
    StoreArray<Particle> particles;

    // Build a first Particle
    PxPyPzEVector momentum(0, 0, 0, 0);
    std::vector<int> daughterIndices;
    for (int i = 0; i < nDaughters; i++) {
      double px =  i * 0.1;
      double py =  i * 0.3;
      double pz =  -i * 0.1 - 0.2;

      PxPyPzEVector mom(px, py, pz, 1);
      // all pions
      int pdgCode = Const::pion.getPDGCode();
      Particle d(mom, pdgCode);
      d.updateMass(pdgCode);
      mom = d.get4Vector();

      const Particle* daughters = particles.appendNew(d);
      daughterIndices.push_back(daughters->getArrayIndex());
      momentum = momentum + mom;
    }
    const Particle* p = particles.appendNew(momentum, 411, Particle::c_Flavored, daughterIndices);


    // Build a second Particle with same momenta, but different mass hyp.
    PxPyPzEVector momentumAlt(0, 0, 0, 0);
    std::vector<int> daughterIndicesAlt;
    for (int i = 0; i < nDaughters; i++) {
      double px =  i * 0.1;
      double py =  i * 0.3;
      double pz =  -i * 0.1 - 0.2;

      PxPyPzEVector mom(px, py, pz, 1);
      // all pions but the first two
      int pdgCode = Const::pion.getPDGCode();
      if (i == 0)
        pdgCode = Const::proton.getPDGCode(); // a proton
      if (i == 1)
        pdgCode = Const::kaon.getPDGCode(); // a K
      Particle d(mom, pdgCode);
      d.updateMass(pdgCode);
      mom = d.get4Vector();

      const Particle* daughters = particles.appendNew(d);
      daughterIndicesAlt.push_back(daughters->getArrayIndex());
      momentumAlt = momentumAlt + mom;
    }
    const Particle* pAlt = particles.appendNew(momentumAlt, 411, Particle::c_Flavored, daughterIndicesAlt);


    // Test the invariant mass under the alternative hypothesis
    std::cout << "mass test" << std::endl;
    const Manager::Var* var = Manager::Instance().getVariable("useAlternativeDaughterHypothesis(M, 0:p+,1:K+)");
    const Manager::Var* varAlt = Manager::Instance().getVariable("M");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), std::get<double>(varAlt->function(pAlt)));

    // check it's really charge-insensitive...
    std::cout << "charge test" << std::endl;
    var = Manager::Instance().getVariable("useAlternativeDaughterHypothesis(M, 0:p+,1:K-)");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), std::get<double>(varAlt->function(pAlt)));

    // check the variable is not changing the 3-momentum
    std::cout << "momentum test" << std::endl;
    var = Manager::Instance().getVariable("useAlternativeDaughterHypothesis(p, 0:p+,1:K-)");
    varAlt = Manager::Instance().getVariable("p");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), std::get<double>(varAlt->function(pAlt)));
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), std::get<double>(varAlt->function(p)));
    EXPECT_FLOAT_EQ(std::get<double>(var->function(pAlt)), std::get<double>(varAlt->function(pAlt)));
  }




  TEST_F(MetaVariableTest, daughterAngle)
  {
    StoreArray<Particle> particles;

    // make a 1 -> 3 particle

    PxPyPzEVector momentum_1(0, 0, 0, 0);
    std::vector<PxPyPzEVector> daughterMomenta_1;
    std::vector<int> daughterIndices_1;

    for (int i = 0; i < 3; i++) {
      PxPyPzEVector mom(i * 0.2, 1, 1, i * 1.0 + 2.0);
      Particle d(mom, (i % 2) ? -11 : 211);
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices_1.push_back(newDaughters->getArrayIndex());
      daughterMomenta_1.push_back(mom);
      momentum_1 = momentum_1 + mom;
    }

    const Particle* compositeDau_1 = particles.appendNew(momentum_1, 411, Particle::c_Flavored, daughterIndices_1);


    // make a 1 -> 2 particle

    PxPyPzEVector momentum_2(0, 0, 0, 0);
    std::vector<PxPyPzEVector> daughterMomenta_2;
    std::vector<int> daughterIndices_2;

    for (int i = 0; i < 2; i++) {
      PxPyPzEVector mom(1, 1, i * 0.3, i * 1.0 + 2.0);
      Particle d(mom, (i % 2) ? -11 : 211);
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices_2.push_back(newDaughters->getArrayIndex());
      daughterMomenta_2.push_back(mom);
      momentum_2 = momentum_2 + mom;
    }

    const Particle* compositeDau_2 = particles.appendNew(momentum_2, 411, Particle::c_Flavored, daughterIndices_2);


    // make the composite particle
    std::vector<int> daughterIndices = {compositeDau_1->getArrayIndex(), compositeDau_2->getArrayIndex()};
    const Particle* p = particles.appendNew(momentum_2 + momentum_1, 111, Particle::c_Unflavored, daughterIndices);


    // Test the invariant mass of several combinations
    const Manager::Var* var = Manager::Instance().getVariable("daughterAngle(0, 1)");
    double v_test = acos(momentum_1.Vect().Unit().Dot(momentum_2.Vect().Unit()));

    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), v_test);

    // this should be a generic combinations
    var = Manager::Instance().getVariable("daughterAngle(0:0, 1:0)");
    v_test = acos(daughterMomenta_1[0].Vect().Unit().Dot(daughterMomenta_2[0].Vect().Unit()));
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), v_test);

    var = Manager::Instance().getVariable("daughterAngle( 1, -1)");
    EXPECT_B2WARNING(std::get<double>(var->function(p)));
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));

    var = Manager::Instance().getVariable("daughterAngle(1, 0:1:0:0:1)");
    EXPECT_B2WARNING(std::get<double>(var->function(p)));
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));

  }

  TEST_F(MetaVariableTest, mcDaughterVariables)
  {

    DataStore::Instance().setInitializeActive(true);
    StoreArray<Particle> particles;
    StoreArray<MCParticle> mcParticles;
    particles.registerRelationTo(mcParticles);
    DataStore::Instance().setInitializeActive(true);
    // make a 1 -> 3 particle

    PxPyPzEVector momentum_1(0, 0, 0, 0);
    std::vector<PxPyPzEVector> daughterMomenta_1;
    std::vector<int> daughterIndices_1;

    for (int i = 0; i < 3; i++) {
      PxPyPzEVector mom(i * 0.2, 1, 1, i * 1.0 + 2.0);
      Particle d(mom, (i % 2) ? -11 : 211);
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices_1.push_back(newDaughters->getArrayIndex());
      daughterMomenta_1.push_back(mom);
      momentum_1 = momentum_1 + mom;

      auto* mcParticle = mcParticles.appendNew();
      mcParticle->setPDG((i % 2) ? -Const::electron.getPDGCode() : Const::pion.getPDGCode());
      mcParticle->setStatus(MCParticle::c_PrimaryParticle);
      mcParticle->set4Vector(mom);
      newDaughters->addRelationTo(mcParticle);
    }

    const Particle* compositeDau_1 = particles.appendNew(momentum_1, 411, Particle::c_Flavored, daughterIndices_1);
    auto* mcCompositeDau_1 = mcParticles.appendNew();
    mcCompositeDau_1->setPDG(411);
    mcCompositeDau_1->setStatus(MCParticle::c_PrimaryParticle);
    mcCompositeDau_1->set4Vector(momentum_1);
    compositeDau_1->addRelationTo(mcCompositeDau_1);

    // make a 1 -> 2 particle

    PxPyPzEVector momentum_2(0, 0, 0, 0);
    std::vector<PxPyPzEVector> daughterMomenta_2;
    std::vector<int> daughterIndices_2;

    for (int i = 0; i < 2; i++) {
      PxPyPzEVector mom(1, 1, i * 0.3, i * 1.0 + 2.0);
      Particle d(mom, (i % 2) ? -11 : 211);
      const Particle* newDaughters = particles.appendNew(d);
      daughterIndices_2.push_back(newDaughters->getArrayIndex());
      daughterMomenta_2.push_back(mom);
      momentum_2 = momentum_2 + mom;

      auto* mcParticle = mcParticles.appendNew();
      mcParticle->setPDG((i % 2) ? -Const::electron.getPDGCode() : Const::pion.getPDGCode());
      mcParticle->setStatus(MCParticle::c_PrimaryParticle);
      mcParticle->set4Vector(mom);
      newDaughters->addRelationTo(mcParticle);
    }

    const Particle* compositeDau_2 = particles.appendNew(momentum_2, 411, Particle::c_Flavored, daughterIndices_2);
    auto* mcCompositeDau_2 = mcParticles.appendNew();
    mcCompositeDau_2->setPDG(411);
    mcCompositeDau_2->setStatus(MCParticle::c_PrimaryParticle);
    mcCompositeDau_2->set4Vector(momentum_2);
    compositeDau_2->addRelationTo(mcCompositeDau_2);

    // make the composite particle
    std::vector<int> daughterIndices = {compositeDau_1->getArrayIndex(), compositeDau_2->getArrayIndex()};
    const Particle* p = particles.appendNew(momentum_2 + momentum_1, 111, Particle::c_Unflavored, daughterIndices);


    // Test mcDaughterAngle
    const Manager::Var* var = Manager::Instance().getVariable("mcDaughterAngle(0, 1)");
    double v_test = acos(momentum_1.Vect().Unit().Dot(momentum_2.Vect().Unit()));
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), v_test);

    var = Manager::Instance().getVariable("mcDaughterAngle(0:0, 1:0)");
    v_test = acos(daughterMomenta_1[0].Vect().Unit().Dot(daughterMomenta_2[0].Vect().Unit()));
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), v_test);

    var = Manager::Instance().getVariable("mcDaughterAngle( 1, -1)");
    EXPECT_B2WARNING(std::get<double>(var->function(p)));
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));

    var = Manager::Instance().getVariable("mcDaughterAngle(1, 0:1:0:0:1)");
    EXPECT_B2WARNING(std::get<double>(var->function(p)));
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));

    // Test mcDaughterDiffOf
    var = Manager::Instance().getVariable("mcDaughterDiffOf(0, 1, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), 0);

    var = Manager::Instance().getVariable("mcDaughterDiffOf(0, NOTINT, PDG)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(p))));

    // Test azimuthal angle as well
    var = Manager::Instance().getVariable("mcDaughterDiffOf(0, 1, phi)");
    ASSERT_NE(var, nullptr);
    v_test = momentum_2.Phi() - momentum_1.Phi();
    EXPECT_FLOAT_EQ(std::get<double>(var->function(p)), v_test);

  }

  TEST_F(MetaVariableTest, varForFirstMCAncestorOfType)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles;
    StoreArray<Particle> particles;
    particles.registerRelationTo(mcParticles);
    StoreArray<Particle>("tempParticles").registerInDataStore();
    StoreArray<Particle>("tempParticles").registerRelationTo(mcParticles);
    StoreObjPtr<ParticleList> DList("D0:vartest");
    DList.registerInDataStore();
    DList.create();
    DList->initialize(421, "D0:vartest");
    DataStore::Instance().setInitializeActive(false);
    PxPyPzEVector momentum;
    PxPyPzEVector momentum_0;
    PxPyPzEVector momentum_1;
    std::vector<int> D_daughterIndices;
    std::vector<int> D_grandDaughterIndices_0;
    std::vector<int> D_grandDaughterIndices_1;


    // Create MC graph for D -> (K0s -> pi+ + pi-) (K0s -> pi+ + pi-)
    MCParticleGraph mcGraph;

    MCParticleGraph::GraphParticle& mcg_m = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_d_0 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_d_1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_gd_0_0 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_gd_0_1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_gd_1_0 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_gd_1_1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_not_child = mcGraph.addParticle();

    mcg_m.setPDG(421);
    mcg_m.set4Vector(PxPyPzEVector(7, 7, 7, 7));
    mcg_d_0.setPDG(-Const::Kshort.getPDGCode());
    mcg_d_0.set4Vector(PxPyPzEVector(6, 6, 6, 6));
    mcg_d_1.setPDG(Const::Kshort.getPDGCode());
    mcg_d_1.set4Vector(PxPyPzEVector(5, 5, 5, 5));
    mcg_gd_0_0.setPDG(Const::pion.getPDGCode());
    mcg_gd_0_0.set4Vector(PxPyPzEVector(4, 4, 4, 4));
    mcg_gd_0_1.setPDG(-Const::pion.getPDGCode());
    mcg_gd_0_1.set4Vector(PxPyPzEVector(3, 3, 3, 3));
    mcg_gd_1_0.setPDG(Const::pion.getPDGCode());
    mcg_gd_1_0.set4Vector(PxPyPzEVector(2, 1, 2, 2));
    mcg_gd_1_1.setPDG(-Const::pion.getPDGCode());
    mcg_gd_1_1.set4Vector(PxPyPzEVector(1, 1, 1, 1));
    mcg_not_child.setPDG(Const::pion.getPDGCode());
    mcg_not_child.set4Vector(PxPyPzEVector(10, 10, 10, 10));

    mcg_d_0.comesFrom(mcg_m);
    mcg_d_1.comesFrom(mcg_m);
    mcg_gd_0_0.comesFrom(mcg_d_0);
    mcg_gd_0_1.comesFrom(mcg_d_0);
    mcg_gd_1_0.comesFrom(mcg_d_1);
    mcg_gd_1_1.comesFrom(mcg_d_1);

    mcGraph.generateList();

    // Get MC Particles from StoreArray
    auto* mc_not_child = mcParticles[0];
    auto* mc_m = mcParticles[1];
    auto* mc_d_0 = mcParticles[2];
    auto* mc_d_1 = mcParticles[3];
    auto* mc_gd_0_0 = mcParticles[4];
    auto* mc_gd_0_1 = mcParticles[5];
    auto* mc_gd_1_0 = mcParticles[6];
    auto* mc_gd_1_1 = mcParticles[7];


    mc_m->setStatus(MCParticle::c_PrimaryParticle);
    mc_d_0->setStatus(MCParticle::c_PrimaryParticle);
    mc_d_1->setStatus(MCParticle::c_PrimaryParticle);
    mc_gd_0_0->setStatus(MCParticle::c_PrimaryParticle);
    mc_gd_0_1->setStatus(MCParticle::c_PrimaryParticle);
    mc_gd_1_0->setStatus(MCParticle::c_PrimaryParticle);
    mc_gd_1_1->setStatus(MCParticle::c_PrimaryParticle);
    mc_not_child->setStatus(MCParticle::c_PrimaryParticle);

    // Creation of D decay: D->K0s(->pi pi) K0s(->pi pi)

    const Particle* D_gd_0_0 = particles.appendNew(PxPyPzEVector(0.0, 1, 1, 1), 211);
    const Particle* D_gd_0_1 = particles.appendNew(PxPyPzEVector(1.0, 1, 1, 1), -211);
    const Particle* D_gd_1_0 = particles.appendNew(PxPyPzEVector(2.0, 1, 1, 1), 211);
    const Particle* D_gd_1_1 = particles.appendNew(PxPyPzEVector(3.0, 1, 1, 1), -211);

    D_grandDaughterIndices_0.push_back(D_gd_0_0->getArrayIndex());
    D_grandDaughterIndices_0.push_back(D_gd_0_1->getArrayIndex());
    D_grandDaughterIndices_1.push_back(D_gd_1_0->getArrayIndex());
    D_grandDaughterIndices_1.push_back(D_gd_1_1->getArrayIndex());
    momentum_0 = D_gd_0_0->get4Vector() + D_gd_0_1->get4Vector();
    momentum_1 = D_gd_1_0->get4Vector() + D_gd_1_1->get4Vector();


    const Particle* D_d_0 = particles.appendNew(momentum_0, 310, Particle::c_Unflavored, D_grandDaughterIndices_0);
    const Particle* D_d_1 = particles.appendNew(momentum_1, 310, Particle::c_Unflavored, D_grandDaughterIndices_1);


    momentum = D_d_0->get4Vector() + D_d_1->get4Vector();
    D_daughterIndices.push_back(D_d_0->getArrayIndex());
    D_daughterIndices.push_back(D_d_1->getArrayIndex());

    const Particle* D_m = particles.appendNew(momentum, 421, Particle::c_Unflavored, D_daughterIndices);
    DList->addParticle(D_m);

    // Particle that is not an child
    const Particle* not_child = particles.appendNew(PxPyPzEVector(5.0, 1, 1, 1), 211);

    // Particle that is not an child and doesn't have MC particle
    const Particle* not_child_2 = particles.appendNew(PxPyPzEVector(6.0, 1, 1, 1), 211);

    // MC matching
    D_gd_0_0->addRelationTo(mc_gd_0_0);
    D_gd_0_1->addRelationTo(mc_gd_0_1);
    D_gd_1_0->addRelationTo(mc_gd_1_0);
    D_gd_1_1->addRelationTo(mc_gd_1_1);
    D_d_0->addRelationTo(mc_d_0);
    D_d_1->addRelationTo(mc_d_1);
    D_m->addRelationTo(mc_m);
    not_child->addRelationTo(mc_not_child);

    // All pions should have common D mother
    const Manager::Var* var_d = Manager::Instance().getVariable("varForFirstMCAncestorOfType(D0, mdstIndex)");
    ASSERT_NE(var_d, nullptr);
    EXPECT_TRUE(std::get<double>(var_d->function(D_gd_0_0)) >= 0);
    EXPECT_FLOAT_EQ(std::get<double>(var_d->function(D_gd_0_0)), std::get<double>(var_d->function(D_gd_0_1)));
    EXPECT_FLOAT_EQ(std::get<double>(var_d->function(D_gd_1_0)), std::get<double>(var_d->function(D_gd_1_1)));
    EXPECT_FLOAT_EQ(std::get<double>(var_d->function(D_gd_0_0)), std::get<double>(var_d->function(D_gd_1_0)));
    EXPECT_FLOAT_EQ(std::get<double>(var_d->function(D_gd_0_1)), std::get<double>(var_d->function(D_gd_1_1)));
    EXPECT_TRUE(std::isnan(std::get<double>(var_d->function(not_child))));
    EXPECT_TRUE(std::isnan(std::get<double>(var_d->function(not_child_2))));


    // // All but they have different K0s mothers
    const Manager::Var* var_310 = Manager::Instance().getVariable("varForFirstMCAncestorOfType(310, mdstIndex)");
    ASSERT_NE(var_310, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var_310->function(D_gd_0_0)), std::get<double>(var_310->function(D_gd_0_1)));
    EXPECT_FLOAT_EQ(std::get<double>(var_310->function(D_gd_1_0)), std::get<double>(var_310->function(D_gd_1_1)));
    EXPECT_NE(std::get<double>(var_310->function(D_gd_0_0)), std::get<double>(var_310->function(D_gd_1_0)));
    EXPECT_NE(std::get<double>(var_310->function(D_gd_0_1)), std::get<double>(var_310->function(D_gd_1_1)));
    EXPECT_TRUE(std::isnan(std::get<double>(var_310->function(not_child))));
    EXPECT_TRUE(std::isnan(std::get<double>(var_310->function(not_child_2))));
    EXPECT_FLOAT_EQ(int(std::get<double>(Manager::Instance().getVariable("varForFirstMCAncestorOfType(310, E)")->function(D_gd_0_0))),
                    10);
  }

  TEST_F(MetaVariableTest, varForNthDaughterOfType)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<Particle> particles;
    PxPyPzEVector momentum;
    PxPyPzEVector momentum_0;
    PxPyPzEVector momentum_1;
    PxPyPzEVector momentum_0_0;
    std::vector<int> B_daughterIndices;
    std::vector<int> B_grandDaughterIndices_0;
    std::vector<int> B_grandDaughterIndices_1;
    std::vector<int> B_grandGrandDaughterIndices_0_0;

    // Creation of B- -> (D*0 -> (D0 -> K- pi+ pi0) pi0) (eta -> gamma gamma) mu- [nu_mu]

    const Particle* kplus = particles.appendNew(PxPyPzEVector(0.0, 1, 1, 1), -321);
    const Particle* piplus = particles.appendNew(PxPyPzEVector(0.0, 1, 1, 1), 211);
    const Particle* pi0_D = particles.appendNew(PxPyPzEVector(0.5, 1, 1, 1), 111);
    B_grandGrandDaughterIndices_0_0.push_back(kplus->getArrayIndex());
    B_grandGrandDaughterIndices_0_0.push_back(piplus->getArrayIndex());
    B_grandGrandDaughterIndices_0_0.push_back(pi0_D->getArrayIndex());
    momentum_0_0 = kplus->get4Vector() + piplus->get4Vector() + pi0_D->get4Vector();
    const Particle* D0 = particles.appendNew(momentum_0_0, 421, Particle::c_Unflavored, B_grandGrandDaughterIndices_0_0);

    const Particle* gamma1 = particles.appendNew(PxPyPzEVector(1.5, 1, 1, 1), 22);
    const Particle* gamma2 = particles.appendNew(PxPyPzEVector(2.5, 1, 1, 1), 22);
    B_grandDaughterIndices_1.push_back(gamma1->getArrayIndex());
    B_grandDaughterIndices_1.push_back(gamma2->getArrayIndex());
    momentum_1 = gamma1->get4Vector() + gamma2->get4Vector();
    const Particle* eta = particles.appendNew(momentum_1, 221, Particle::c_Unflavored, B_grandDaughterIndices_1);

    const Particle* pi0_Dstar = particles.appendNew(PxPyPzEVector(3.5, 1, 1, 1), 111);
    B_grandDaughterIndices_0.push_back(D0->getArrayIndex());
    B_grandDaughterIndices_0.push_back(pi0_Dstar->getArrayIndex());
    momentum_0 = D0->get4Vector() + pi0_Dstar->get4Vector();
    const Particle* Dstar0 = particles.appendNew(momentum_0, 423, Particle::c_Unflavored, B_grandDaughterIndices_0);

    const Particle* muminus = particles.appendNew(PxPyPzEVector(4.5, 1, 1, 1), 13);
    B_daughterIndices.push_back(Dstar0->getArrayIndex());
    B_daughterIndices.push_back(eta->getArrayIndex());
    B_daughterIndices.push_back(muminus->getArrayIndex());
    momentum = Dstar0->get4Vector() + eta->get4Vector() + muminus->get4Vector();
    const Particle* Bminus = particles.appendNew(momentum, -521, Particle::c_Unflavored, B_daughterIndices);

    // Test many combinations of n and depth
    const Manager::Var* var_pdg_pi0_1 = Manager::Instance().getVariable("varForNthDaughterOfType(111, 1, px, 3)");
    const Manager::Var* var_pdg_pi0_2 = Manager::Instance().getVariable("varForNthDaughterOfType(111, 2, px, 3)");
    const Manager::Var* var_pdg_pi0_3 = Manager::Instance().getVariable("varForNthDaughterOfType(111, 3, px, 3)");
    const Manager::Var* var_pdg_pi0_4 = Manager::Instance().getVariable("varForNthDaughterOfType(111, 2, px, 1)");
    const Manager::Var* var_pdg_pi0_5 = Manager::Instance().getVariable("varForNthDaughterOfType(111, 2, px)");
    const Manager::Var* var_name_pi0 = Manager::Instance().getVariable("varForNthDaughterOfType(pi0, 1, px, 3)");
    const Manager::Var* var_pdg_gamma_1 = Manager::Instance().getVariable("varForNthDaughterOfType(22, 1, px, 3)");
    const Manager::Var* var_pdg_gamma_2 = Manager::Instance().getVariable("varForNthDaughterOfType(22, 2, px, 3)");
    const Manager::Var* var_pdg_gamma_3 = Manager::Instance().getVariable("varForNthDaughterOfType(22, 3, px, 3)");
    const Manager::Var* var_pdg_gamma_4 = Manager::Instance().getVariable("varForNthDaughterOfType(22, 1, px, 1)");
    const Manager::Var* var_name_mu_1 = Manager::Instance().getVariable("varForNthDaughterOfType(mu-, 1, px, 1)");
    const Manager::Var* var_name_mu_2 = Manager::Instance().getVariable("varForNthDaughterOfType(mu-, 1, px)");
    const Manager::Var* var_pdg_kshort_1 = Manager::Instance().getVariable("varForNthDaughterOfType(310, 1, px, 3)");

    EXPECT_FLOAT_EQ(std::get<double>(var_pdg_pi0_1->function(Bminus)), 3.5);
    EXPECT_FLOAT_EQ(std::get<double>(var_pdg_pi0_2->function(Bminus)), 0.5);
    EXPECT_TRUE(std::isnan(std::get<double>(var_pdg_pi0_3->function(Bminus))));
    EXPECT_TRUE(std::isnan(std::get<double>(var_pdg_pi0_4->function(Bminus))));
    EXPECT_TRUE(std::isnan(std::get<double>(var_pdg_pi0_5->function(Bminus))));
    EXPECT_FLOAT_EQ(std::get<double>(var_name_pi0->function(Bminus)), 3.5);
    EXPECT_FLOAT_EQ(std::get<double>(var_pdg_gamma_1->function(Bminus)), 1.5);
    EXPECT_FLOAT_EQ(std::get<double>(var_pdg_gamma_2->function(Bminus)), 2.5);
    EXPECT_TRUE(std::isnan(std::get<double>(var_pdg_gamma_3->function(Bminus))));
    EXPECT_TRUE(std::isnan(std::get<double>(var_pdg_gamma_4->function(Bminus))));
    EXPECT_FLOAT_EQ(std::get<double>(var_name_mu_1->function(Bminus)), 4.5);
    EXPECT_FLOAT_EQ(std::get<double>(var_name_mu_2->function(Bminus)), 4.5);
    EXPECT_TRUE(std::isnan(std::get<double>(var_pdg_kshort_1->function(Bminus))));
  }

  TEST_F(MetaVariableTest, isDescendantOfList)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreObjPtr<ParticleList> DList("D0:vartest");
    DList.registerInDataStore();
    DList.create();
    DList->initialize(421, "D0:vartest");
    StoreObjPtr<ParticleList> BList("B:vartest");
    BList.registerInDataStore();
    BList.create();
    BList->initialize(521, "B:vartest");
    DataStore::Instance().setInitializeActive(false);

    PxPyPzEVector momentum;
    PxPyPzEVector momentum_0;
    PxPyPzEVector momentum_1;
    StoreArray<Particle> particles;
    std::vector<int> D_daughterIndices;
    std::vector<int> D_grandDaughterIndices_0;
    std::vector<int> D_grandDaughterIndices_1;
    std::vector<int> B_daughterIndices;
    std::vector<int> B_grandDaughterIndices;
    std::vector<int> B_grandGrandDaughterIndices;

    // Creation of D decay: D->K0s(->pi pi) K0s(->pi pi)

    const Particle* D_gd_0_0 = particles.appendNew(PxPyPzEVector(0.0, 1, 1, 1), 211, Particle::c_Flavored, Particle::c_Track, 0);
    const Particle* D_gd_0_1 = particles.appendNew(PxPyPzEVector(1.0, 1, 1, 1), -211, Particle::c_Flavored, Particle::c_Track, 1);
    const Particle* D_gd_1_0 = particles.appendNew(PxPyPzEVector(2.0, 1, 1, 1), 211, Particle::c_Flavored, Particle::c_Track, 2);
    const Particle* D_gd_1_1 = particles.appendNew(PxPyPzEVector(3.0, 1, 1, 1), -211, Particle::c_Flavored, Particle::c_Track, 3);

    D_grandDaughterIndices_0.push_back(D_gd_0_0->getArrayIndex());
    D_grandDaughterIndices_0.push_back(D_gd_0_1->getArrayIndex());
    D_grandDaughterIndices_1.push_back(D_gd_1_0->getArrayIndex());
    D_grandDaughterIndices_1.push_back(D_gd_1_1->getArrayIndex());
    momentum_0 = D_gd_0_0->get4Vector() + D_gd_0_1->get4Vector();
    momentum_1 = D_gd_1_0->get4Vector() + D_gd_1_1->get4Vector();


    const Particle* D_d_0 = particles.appendNew(momentum_0, 310, Particle::c_Unflavored, D_grandDaughterIndices_0);
    const Particle* D_d_1 = particles.appendNew(momentum_1, 310, Particle::c_Unflavored, D_grandDaughterIndices_1);


    momentum = D_d_0->get4Vector() + D_d_1->get4Vector();
    D_daughterIndices.push_back(D_d_0->getArrayIndex());
    D_daughterIndices.push_back(D_d_1->getArrayIndex());

    const Particle* D_m = particles.appendNew(momentum, 421, Particle::c_Unflavored, D_daughterIndices);
    DList->addParticle(D_m);

    // Creation of B decay B -> D(->K0s(->pi pi) pi) pi

    const Particle* B_d_1 = particles.appendNew(PxPyPzEVector(0.0, 1, 1, 1), 211, Particle::c_Flavored, Particle::c_Track, 4);
    const Particle* B_gd_0_1 = particles.appendNew(PxPyPzEVector(1.0, 1, 1, 1), -211, Particle::c_Flavored, Particle::c_Track, 5);
    const Particle* B_ggd_0_0_0 = particles.appendNew(PxPyPzEVector(2.0, 1, 1, 1), 211, Particle::c_Flavored, Particle::c_Track, 6);
    const Particle* B_ggd_0_0_1 = particles.appendNew(PxPyPzEVector(3.0, 1, 1, 1), -211, Particle::c_Flavored, Particle::c_Track, 7);

    B_grandGrandDaughterIndices.push_back(B_ggd_0_0_0->getArrayIndex());
    B_grandGrandDaughterIndices.push_back(B_ggd_0_0_1->getArrayIndex());
    momentum_0 = B_ggd_0_0_0->get4Vector() + B_ggd_0_0_1->get4Vector();
    const Particle* B_gd_0_0 = particles.appendNew(momentum_0, 310, Particle::c_Unflavored, B_grandGrandDaughterIndices);

    B_grandDaughterIndices.push_back(B_gd_0_0->getArrayIndex());
    B_grandDaughterIndices.push_back(B_gd_0_1->getArrayIndex());
    momentum_1 = B_gd_0_0->get4Vector() + B_gd_0_1->get4Vector();
    const Particle* B_d_0 = particles.appendNew(momentum_1, -411, Particle::c_Unflavored, B_grandDaughterIndices);

    B_daughterIndices.push_back(B_d_0->getArrayIndex());
    B_daughterIndices.push_back(B_d_1->getArrayIndex());
    momentum = B_d_0->get4Vector() + B_d_1->get4Vector();
    const Particle* B_m = particles.appendNew(momentum, 521, Particle::c_Unflavored, B_daughterIndices);
    BList->addParticle(B_m);

    // Particle that is not an child
    const Particle* not_child = particles.appendNew(PxPyPzEVector(5.0, 1, 1, 1), 211, Particle::c_Flavored, Particle::c_Track, 8);


    const Manager::Var* var_0 = Manager::Instance().getVariable("isDescendantOfList(D0:vartest)");
    ASSERT_NE(var_0, nullptr);
    EXPECT_TRUE(std::get<bool>(var_0->function(D_gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_0->function(D_gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_0->function(D_gd_1_0)));
    EXPECT_TRUE(std::get<bool>(var_0->function(D_gd_1_1)));
    EXPECT_TRUE(std::get<bool>(var_0->function(D_d_0)));
    EXPECT_TRUE(std::get<bool>(var_0->function(D_d_1)));
    EXPECT_FALSE(std::get<bool>(var_0->function(B_ggd_0_0_0)));
    EXPECT_FALSE(std::get<bool>(var_0->function(B_ggd_0_0_1)));
    EXPECT_FALSE(std::get<bool>(var_0->function(B_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_0->function(B_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_0->function(B_d_0)));
    EXPECT_FALSE(std::get<bool>(var_0->function(B_d_1)));
    EXPECT_FALSE(std::get<bool>(var_0->function(not_child)));

    const Manager::Var* var_0a = Manager::Instance().getVariable("isDaughterOfList(D0:vartest)");
    ASSERT_NE(var_0a, nullptr);
    EXPECT_FALSE(std::get<bool>(var_0a->function(D_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_0a->function(D_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_0a->function(D_gd_1_0)));
    EXPECT_FALSE(std::get<bool>(var_0a->function(D_gd_1_1)));
    EXPECT_TRUE(std::get<bool>(var_0a->function(D_d_0)));
    EXPECT_TRUE(std::get<bool>(var_0a->function(D_d_1)));
    EXPECT_FALSE(std::get<bool>(var_0a->function(B_ggd_0_0_0)));
    EXPECT_FALSE(std::get<bool>(var_0a->function(B_ggd_0_0_1)));
    EXPECT_FALSE(std::get<bool>(var_0a->function(B_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_0a->function(B_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_0a->function(B_d_0)));
    EXPECT_FALSE(std::get<bool>(var_0a->function(B_d_1)));
    EXPECT_FALSE(std::get<bool>(var_0a->function(not_child)));

    const Manager::Var* var_0b = Manager::Instance().getVariable("isGrandDaughterOfList(D0:vartest)");
    ASSERT_NE(var_0b, nullptr);
    EXPECT_TRUE(std::get<bool>(var_0b->function(D_gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_0b->function(D_gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_0b->function(D_gd_1_0)));
    EXPECT_TRUE(std::get<bool>(var_0b->function(D_gd_1_1)));
    EXPECT_FALSE(std::get<bool>(var_0b->function(D_d_0)));
    EXPECT_FALSE(std::get<bool>(var_0b->function(D_d_1)));
    EXPECT_FALSE(std::get<bool>(var_0b->function(B_ggd_0_0_0)));
    EXPECT_FALSE(std::get<bool>(var_0b->function(B_ggd_0_0_1)));
    EXPECT_FALSE(std::get<bool>(var_0b->function(B_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_0b->function(B_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_0b->function(B_d_0)));
    EXPECT_FALSE(std::get<bool>(var_0b->function(B_d_1)));
    EXPECT_FALSE(std::get<bool>(var_0b->function(not_child)));

    const Manager::Var* var_1 = Manager::Instance().getVariable("isDescendantOfList(D0:vartest, 1)");
    ASSERT_NE(var_1, nullptr);
    EXPECT_FALSE(std::get<bool>(var_1->function(D_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_1->function(D_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_1->function(D_gd_1_0)));
    EXPECT_FALSE(std::get<bool>(var_1->function(D_gd_1_1)));
    EXPECT_TRUE(std::get<bool>(var_1->function(D_d_0)));
    EXPECT_TRUE(std::get<bool>(var_1->function(D_d_1)));
    EXPECT_FALSE(std::get<bool>(var_1->function(B_ggd_0_0_0)));
    EXPECT_FALSE(std::get<bool>(var_1->function(B_ggd_0_0_1)));
    EXPECT_FALSE(std::get<bool>(var_1->function(B_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_1->function(B_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_1->function(B_d_0)));
    EXPECT_FALSE(std::get<bool>(var_1->function(B_d_1)));
    EXPECT_FALSE(std::get<bool>(var_1->function(not_child)));

    const Manager::Var* var_2 = Manager::Instance().getVariable("isDescendantOfList(D0:vartest, 2)");
    ASSERT_NE(var_2, nullptr);
    EXPECT_TRUE(std::get<bool>(var_2->function(D_gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_2->function(D_gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_2->function(D_gd_1_0)));
    EXPECT_TRUE(std::get<bool>(var_2->function(D_gd_1_1)));
    EXPECT_FALSE(std::get<bool>(var_2->function(D_d_0)));
    EXPECT_FALSE(std::get<bool>(var_2->function(D_d_1)));
    EXPECT_FALSE(std::get<bool>(var_2->function(B_ggd_0_0_0)));
    EXPECT_FALSE(std::get<bool>(var_2->function(B_ggd_0_0_1)));
    EXPECT_FALSE(std::get<bool>(var_2->function(B_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_2->function(B_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_2->function(B_d_0)));
    EXPECT_FALSE(std::get<bool>(var_2->function(B_d_1)));
    EXPECT_FALSE(std::get<bool>(var_2->function(not_child)));

    const Manager::Var* var_3 = Manager::Instance().getVariable("isDescendantOfList(D0:vartest, B:vartest)");
    ASSERT_NE(var_3, nullptr);
    EXPECT_TRUE(std::get<bool>(var_3->function(D_gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_3->function(D_gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_3->function(D_gd_1_0)));
    EXPECT_TRUE(std::get<bool>(var_3->function(D_gd_1_1)));
    EXPECT_TRUE(std::get<bool>(var_3->function(D_d_0)));
    EXPECT_TRUE(std::get<bool>(var_3->function(D_d_1)));
    EXPECT_TRUE(std::get<bool>(var_3->function(B_ggd_0_0_0)));
    EXPECT_TRUE(std::get<bool>(var_3->function(B_ggd_0_0_1)));
    EXPECT_TRUE(std::get<bool>(var_3->function(B_gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_3->function(B_gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_3->function(B_d_0)));
    EXPECT_TRUE(std::get<bool>(var_3->function(B_d_1)));
    EXPECT_FALSE(std::get<bool>(var_3->function(not_child)));

    const Manager::Var* var_4 = Manager::Instance().getVariable("isDescendantOfList(D0:vartest, B:vartest, -1)");
    ASSERT_NE(var_4, nullptr);
    EXPECT_TRUE(std::get<bool>(var_4->function(D_gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_4->function(D_gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_4->function(D_gd_1_0)));
    EXPECT_TRUE(std::get<bool>(var_4->function(D_gd_1_1)));
    EXPECT_TRUE(std::get<bool>(var_4->function(D_d_0)));
    EXPECT_TRUE(std::get<bool>(var_4->function(D_d_1)));
    EXPECT_TRUE(std::get<bool>(var_4->function(B_ggd_0_0_0)));
    EXPECT_TRUE(std::get<bool>(var_4->function(B_ggd_0_0_1)));
    EXPECT_TRUE(std::get<bool>(var_4->function(B_gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_4->function(B_gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_4->function(B_d_0)));
    EXPECT_TRUE(std::get<bool>(var_4->function(B_d_1)));
    EXPECT_FALSE(std::get<bool>(var_4->function(not_child)));

    const Manager::Var* var_5 = Manager::Instance().getVariable("isDescendantOfList(D0:vartest, B:vartest, 1)");
    ASSERT_NE(var_5, nullptr);
    EXPECT_FALSE(std::get<bool>(var_5->function(D_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_5->function(D_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_5->function(D_gd_1_0)));
    EXPECT_FALSE(std::get<bool>(var_5->function(D_gd_1_1)));
    EXPECT_TRUE(std::get<bool>(var_5->function(D_d_0)));
    EXPECT_TRUE(std::get<bool>(var_5->function(D_d_1)));
    EXPECT_FALSE(std::get<bool>(var_5->function(B_ggd_0_0_0)));
    EXPECT_FALSE(std::get<bool>(var_5->function(B_ggd_0_0_1)));
    EXPECT_FALSE(std::get<bool>(var_5->function(B_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_5->function(B_gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_5->function(B_d_0)));
    EXPECT_TRUE(std::get<bool>(var_5->function(B_d_1)));
    EXPECT_FALSE(std::get<bool>(var_5->function(not_child)));

    const Manager::Var* var_6 = Manager::Instance().getVariable("isDescendantOfList(D0:vartest, B:vartest, 2)");
    ASSERT_NE(var_6, nullptr);
    EXPECT_TRUE(std::get<bool>(var_6->function(D_gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_6->function(D_gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_6->function(D_gd_1_0)));
    EXPECT_TRUE(std::get<bool>(var_6->function(D_gd_1_1)));
    EXPECT_FALSE(std::get<bool>(var_6->function(D_d_0)));
    EXPECT_FALSE(std::get<bool>(var_6->function(D_d_1)));
    EXPECT_FALSE(std::get<bool>(var_6->function(B_ggd_0_0_0)));
    EXPECT_FALSE(std::get<bool>(var_6->function(B_ggd_0_0_1)));
    EXPECT_TRUE(std::get<bool>(var_6->function(B_gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_6->function(B_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_6->function(B_d_0)));
    EXPECT_FALSE(std::get<bool>(var_6->function(B_d_1)));
    EXPECT_FALSE(std::get<bool>(var_6->function(not_child)));

    const Manager::Var* var_7 = Manager::Instance().getVariable("isDescendantOfList(D0:vartest, B:vartest, 3)");
    ASSERT_NE(var_7, nullptr);
    EXPECT_FALSE(std::get<bool>(var_7->function(D_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_7->function(D_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_7->function(D_gd_1_0)));
    EXPECT_FALSE(std::get<bool>(var_7->function(D_gd_1_1)));
    EXPECT_FALSE(std::get<bool>(var_7->function(D_d_0)));
    EXPECT_FALSE(std::get<bool>(var_7->function(D_d_1)));
    EXPECT_TRUE(std::get<bool>(var_7->function(B_ggd_0_0_0)));
    EXPECT_TRUE(std::get<bool>(var_7->function(B_ggd_0_0_1)));
    EXPECT_FALSE(std::get<bool>(var_7->function(B_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_7->function(B_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_7->function(B_d_0)));
    EXPECT_FALSE(std::get<bool>(var_7->function(B_d_1)));
    EXPECT_FALSE(std::get<bool>(var_7->function(not_child)));
  }


  TEST_F(MetaVariableTest, isMCDescendantOfList)
  {
    DataStore::Instance().setInitializeActive(true);
    StoreArray<MCParticle> mcParticles;
    StoreArray<Particle> particles;
    particles.registerRelationTo(mcParticles);
    StoreObjPtr<ParticleList> BList("B:vartest");
    BList.registerInDataStore();
    BList.create();
    BList->initialize(521, "B:vartest");
    StoreObjPtr<ParticleList> DList("D0:vartest");
    DList.registerInDataStore();
    DList.create();
    DList->initialize(421, "D0:vartest");
    DataStore::Instance().setInitializeActive(false);
    PxPyPzEVector momentum;
    PxPyPzEVector momentum_0;
    PxPyPzEVector momentum_1;
    std::vector<int> daughterIndices;
    std::vector<int> grandDaughterIndices;
    std::vector<int> grandGrandDaughterIndices;
    std::vector<int> D_daughterIndices;
    std::vector<int> D_grandDaughterIndices_0;
    std::vector<int> D_grandDaughterIndices_1;


    // Create MC graph for B+ -> (D -> (K0s -> pi+ + pi-) pi-)  + pi+
    MCParticleGraph mcGraph;

    MCParticleGraph::GraphParticle& mcg_m = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_d_0 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_d_1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_gd_0_0 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_gd_0_1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_ggd_0_0_0 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_ggd_0_0_1 = mcGraph.addParticle();
    MCParticleGraph::GraphParticle& mcg_not_child = mcGraph.addParticle();

    mcg_m.setPDG(521);
    mcg_d_0.setPDG(-411);
    mcg_d_1.setPDG(Const::pion.getPDGCode());
    mcg_gd_0_0.setPDG(Const::Kshort.getPDGCode());
    mcg_gd_0_1.setPDG(-Const::pion.getPDGCode());
    mcg_ggd_0_0_0.setPDG(Const::pion.getPDGCode());
    mcg_ggd_0_0_1.setPDG(-Const::pion.getPDGCode());
    mcg_not_child.setPDG(Const::pion.getPDGCode());

    mcg_d_0.comesFrom(mcg_m);
    mcg_d_1.comesFrom(mcg_m);
    mcg_gd_0_0.comesFrom(mcg_d_0);
    mcg_gd_0_1.comesFrom(mcg_d_0);
    mcg_ggd_0_0_0.comesFrom(mcg_gd_0_1);
    mcg_ggd_0_0_1.comesFrom(mcg_gd_0_1);

    mcGraph.generateList();

    // Get MC Particles from StoreArray
    auto* mc_m = mcParticles[0];
    auto* mc_d_0 = mcParticles[1];
    auto* mc_d_1 = mcParticles[2];
    auto* mc_gd_0_0 = mcParticles[3];
    auto* mc_gd_0_1 = mcParticles[4];
    auto* mc_ggd_0_0_0 = mcParticles[5];
    auto* mc_ggd_0_0_1 = mcParticles[6];
    auto* mc_not_child = mcParticles[7];

    mc_m->setStatus(MCParticle::c_PrimaryParticle);
    mc_d_0->setStatus(MCParticle::c_PrimaryParticle);
    mc_d_1->setStatus(MCParticle::c_PrimaryParticle);
    mc_gd_0_0->setStatus(MCParticle::c_PrimaryParticle);
    mc_gd_0_1->setStatus(MCParticle::c_PrimaryParticle);
    mc_ggd_0_0_0->setStatus(MCParticle::c_PrimaryParticle);
    mc_ggd_0_0_1->setStatus(MCParticle::c_PrimaryParticle);
    mc_not_child->setStatus(MCParticle::c_PrimaryParticle);

    // Creation of D decay: D->K0s(->pi pi) K0s(->pi pi) (not matched)

    const Particle* D_gd_0_0 = particles.appendNew(PxPyPzEVector(0.0, 1, 1, 1), 211);
    const Particle* D_gd_0_1 = particles.appendNew(PxPyPzEVector(1.0, 1, 1, 1), -211);
    const Particle* D_gd_1_0 = particles.appendNew(PxPyPzEVector(2.0, 1, 1, 1), 211);
    const Particle* D_gd_1_1 = particles.appendNew(PxPyPzEVector(3.0, 1, 1, 1), -211);

    D_grandDaughterIndices_0.push_back(D_gd_0_0->getArrayIndex());
    D_grandDaughterIndices_0.push_back(D_gd_0_1->getArrayIndex());
    D_grandDaughterIndices_1.push_back(D_gd_1_0->getArrayIndex());
    D_grandDaughterIndices_1.push_back(D_gd_1_1->getArrayIndex());
    momentum_0 = D_gd_0_0->get4Vector() + D_gd_0_1->get4Vector();
    momentum_1 = D_gd_1_0->get4Vector() + D_gd_1_1->get4Vector();


    const Particle* D_d_0 = particles.appendNew(momentum_0, 310, Particle::c_Unflavored, D_grandDaughterIndices_0);
    const Particle* D_d_1 = particles.appendNew(momentum_1, 310, Particle::c_Unflavored, D_grandDaughterIndices_1);


    momentum = D_d_0->get4Vector() + D_d_1->get4Vector();
    D_daughterIndices.push_back(D_d_0->getArrayIndex());
    D_daughterIndices.push_back(D_d_1->getArrayIndex());

    const Particle* D_m = particles.appendNew(momentum, 421, Particle::c_Unflavored, D_daughterIndices);
    DList->addParticle(D_m);

    // Creating B decay
    const Particle* d_1 = particles.appendNew(PxPyPzEVector(0.0, 1, 1, 1), 211);
    const Particle* gd_0_1 = particles.appendNew(PxPyPzEVector(1.0, 1, 1, 1), -211);
    const Particle* ggd_0_0_0 = particles.appendNew(PxPyPzEVector(2.0, 1, 1, 1), 211);
    const Particle* ggd_0_0_1 = particles.appendNew(PxPyPzEVector(3.0, 1, 1, 1), -211);

    grandGrandDaughterIndices.push_back(ggd_0_0_0->getArrayIndex());
    grandGrandDaughterIndices.push_back(ggd_0_0_1->getArrayIndex());
    momentum_0 = ggd_0_0_0->get4Vector() + ggd_0_0_1->get4Vector();
    const Particle* gd_0_0 = particles.appendNew(momentum_0, 310, Particle::c_Unflavored, grandGrandDaughterIndices);

    grandDaughterIndices.push_back(gd_0_0->getArrayIndex());
    grandDaughterIndices.push_back(gd_0_1->getArrayIndex());
    momentum_1 = gd_0_0->get4Vector() + gd_0_1->get4Vector();
    const Particle* d_0 = particles.appendNew(momentum_1, -411, Particle::c_Unflavored, grandDaughterIndices);

    daughterIndices.push_back(d_0->getArrayIndex());
    daughterIndices.push_back(d_1->getArrayIndex());
    momentum = d_0->get4Vector() + d_1->get4Vector();
    const Particle* m = particles.appendNew(momentum, 521, Particle::c_Unflavored, daughterIndices);
    BList->addParticle(m);

    // Particle that is not an child
    const Particle* not_child = particles.appendNew(PxPyPzEVector(5.0, 1, 1, 1), 211);

    // Particle that is not an child and doesn't have MC particle
    const Particle* not_child_2 = particles.appendNew(PxPyPzEVector(6.0, 1, 1, 1), 211);

    gd_0_0->addRelationTo(mc_gd_0_0);
    gd_0_1->addRelationTo(mc_gd_0_1);
    ggd_0_0_0->addRelationTo(mc_ggd_0_0_0);
    ggd_0_0_1->addRelationTo(mc_ggd_0_0_1);
    d_0->addRelationTo(mc_d_0);
    d_1->addRelationTo(mc_d_1);
    m->addRelationTo(mc_m);
    not_child->addRelationTo(mc_not_child);

    const Manager::Var* var_0 = Manager::Instance().getVariable("isMCDescendantOfList(B:vartest)");
    ASSERT_NE(var_0, nullptr);
    EXPECT_FALSE(std::get<bool>(var_0->function(D_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_0->function(D_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_0->function(D_gd_1_0)));
    EXPECT_FALSE(std::get<bool>(var_0->function(D_gd_1_1)));
    EXPECT_FALSE(std::get<bool>(var_0->function(D_d_0)));
    EXPECT_FALSE(std::get<bool>(var_0->function(D_d_1)));
    EXPECT_TRUE(std::get<bool>(var_0->function(ggd_0_0_0)));
    EXPECT_TRUE(std::get<bool>(var_0->function(ggd_0_0_1)));
    EXPECT_TRUE(std::get<bool>(var_0->function(gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_0->function(gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_0->function(d_0)));
    EXPECT_TRUE(std::get<bool>(var_0->function(d_1)));
    EXPECT_FALSE(std::get<bool>(var_0->function(not_child)));
    EXPECT_FALSE(std::get<bool>(var_0->function(not_child_2)));

    const Manager::Var* var_1 = Manager::Instance().getVariable("isMCDescendantOfList(B:vartest, D0:vartest)");
    ASSERT_NE(var_1, nullptr);
    EXPECT_FALSE(std::get<bool>(var_1->function(D_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_1->function(D_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_1->function(D_gd_1_0)));
    EXPECT_FALSE(std::get<bool>(var_1->function(D_gd_1_1)));
    EXPECT_FALSE(std::get<bool>(var_1->function(D_d_0)));
    EXPECT_FALSE(std::get<bool>(var_1->function(D_d_1)));
    EXPECT_TRUE(std::get<bool>(var_1->function(ggd_0_0_0)));
    EXPECT_TRUE(std::get<bool>(var_1->function(ggd_0_0_1)));
    EXPECT_TRUE(std::get<bool>(var_1->function(gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_1->function(gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_1->function(d_0)));
    EXPECT_TRUE(std::get<bool>(var_1->function(d_1)));
    EXPECT_FALSE(std::get<bool>(var_1->function(not_child)));
    EXPECT_FALSE(std::get<bool>(var_1->function(not_child_2)));

    const Manager::Var* var_2 = Manager::Instance().getVariable("isMCDescendantOfList(B:vartest, -1)");
    ASSERT_NE(var_2, nullptr);
    EXPECT_FALSE(std::get<bool>(var_2->function(D_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_2->function(D_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_2->function(D_gd_1_0)));
    EXPECT_FALSE(std::get<bool>(var_2->function(D_gd_1_1)));
    EXPECT_FALSE(std::get<bool>(var_2->function(D_d_0)));
    EXPECT_FALSE(std::get<bool>(var_2->function(D_d_1)));
    EXPECT_TRUE(std::get<bool>(var_2->function(ggd_0_0_0)));
    EXPECT_TRUE(std::get<bool>(var_2->function(ggd_0_0_1)));
    EXPECT_TRUE(std::get<bool>(var_2->function(gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_2->function(gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_2->function(d_0)));
    EXPECT_TRUE(std::get<bool>(var_2->function(d_1)));
    EXPECT_FALSE(std::get<bool>(var_2->function(not_child)));
    EXPECT_FALSE(std::get<bool>(var_2->function(not_child_2)));

    const Manager::Var* var_3 = Manager::Instance().getVariable("isMCDescendantOfList(B:vartest, 1)");
    ASSERT_NE(var_3, nullptr);
    EXPECT_FALSE(std::get<bool>(var_3->function(D_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_3->function(D_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_3->function(D_gd_1_0)));
    EXPECT_FALSE(std::get<bool>(var_3->function(D_gd_1_1)));
    EXPECT_FALSE(std::get<bool>(var_3->function(D_d_0)));
    EXPECT_FALSE(std::get<bool>(var_3->function(D_d_1)));
    EXPECT_FALSE(std::get<bool>(var_3->function(ggd_0_0_0)));
    EXPECT_FALSE(std::get<bool>(var_3->function(ggd_0_0_1)));
    EXPECT_FALSE(std::get<bool>(var_3->function(gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_3->function(gd_0_1)));
    EXPECT_TRUE(std::get<bool>(var_3->function(d_0)));
    EXPECT_TRUE(std::get<bool>(var_3->function(d_1)));
    EXPECT_FALSE(std::get<bool>(var_3->function(not_child)));
    EXPECT_FALSE(std::get<bool>(var_3->function(not_child_2)));

    const Manager::Var* var_4 = Manager::Instance().getVariable("isMCDescendantOfList(B:vartest, 2)");
    ASSERT_NE(var_4, nullptr);
    EXPECT_FALSE(std::get<bool>(var_4->function(D_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_4->function(D_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_4->function(D_gd_1_0)));
    EXPECT_FALSE(std::get<bool>(var_4->function(D_gd_1_1)));
    EXPECT_FALSE(std::get<bool>(var_4->function(D_d_0)));
    EXPECT_FALSE(std::get<bool>(var_4->function(D_d_1)));
    EXPECT_FALSE(std::get<bool>(var_4->function(ggd_0_0_0)));
    EXPECT_FALSE(std::get<bool>(var_4->function(ggd_0_0_1)));
    EXPECT_TRUE(std::get<bool>(var_4->function(gd_0_0)));
    EXPECT_TRUE(std::get<bool>(var_4->function(gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_4->function(d_0)));
    EXPECT_FALSE(std::get<bool>(var_4->function(d_1)));
    EXPECT_FALSE(std::get<bool>(var_4->function(not_child)));
    EXPECT_FALSE(std::get<bool>(var_4->function(not_child_2)));


    const Manager::Var* var_5 = Manager::Instance().getVariable("isMCDescendantOfList(B:vartest, 3)");
    ASSERT_NE(var_5, nullptr);
    EXPECT_FALSE(std::get<bool>(var_5->function(D_gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_5->function(D_gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_5->function(D_gd_1_0)));
    EXPECT_FALSE(std::get<bool>(var_5->function(D_gd_1_1)));
    EXPECT_FALSE(std::get<bool>(var_5->function(D_d_0)));
    EXPECT_FALSE(std::get<bool>(var_5->function(D_d_1)));
    EXPECT_TRUE(std::get<bool>(var_5->function(ggd_0_0_0)));
    EXPECT_TRUE(std::get<bool>(var_5->function(ggd_0_0_1)));
    EXPECT_FALSE(std::get<bool>(var_5->function(gd_0_0)));
    EXPECT_FALSE(std::get<bool>(var_5->function(gd_0_1)));
    EXPECT_FALSE(std::get<bool>(var_5->function(d_0)));
    EXPECT_FALSE(std::get<bool>(var_5->function(d_1)));
    EXPECT_FALSE(std::get<bool>(var_5->function(not_child)));
    EXPECT_FALSE(std::get<bool>(var_5->function(not_child_2)));
  }


  class ParameterVariableTest : public ::testing::Test {
  protected:
    /** register Particle array + ParticleExtraInfoMap object. */
    void SetUp() override
    {
      DataStore::Instance().setInitializeActive(true);
      StoreArray<Particle>().registerInDataStore();
      StoreArray<Particle> particles;
      StoreObjPtr<ParticleExtraInfoMap>().registerInDataStore();
      DataStore::Instance().setInitializeActive(false);

      PxPyPzEVector motherMomentum;
      TMatrixFSym error(7);
      error.Zero();
      error(0, 0) = 0.05;
      error(1, 1) = 0.2;
      error(2, 2) = 0.4;
      error(3, 3) = 0.01;

      Particle pip(PxPyPzEVector(0.5, -0.774, 0, sqrt(.25 + 0.774 * 0.774 + Const::pionMass * Const::pionMass)),
                   Const::pion.getPDGCode());
      motherMomentum += pip.get4Vector();
      pip.setMomentumVertexErrorMatrix(error);
      const Particle* newpip = particles.appendNew(pip);
      Particle pim(PxPyPzEVector(-0.5, 0.774, 0, sqrt(.25 + 0.774 * 0.774 + Const::pionMass * Const::pionMass)),
                   -Const::pion.getPDGCode());
      motherMomentum += pim.get4Vector();
      pim.setMomentumVertexErrorMatrix(error);
      const Particle* newpim = particles.appendNew(pim);

      error(0, 0) = 0.02;
      error(1, 1) = 0.1;
      error(4, 4) = 0.04;
      error(5, 5) = 0.00875;
      error(6, 6) = 0.01;

      Particle Dz(motherMomentum, 421, Particle::c_Flavored, Particle::c_Composite, 0);
      Dz.appendDaughter(newpip);
      Dz.appendDaughter(newpim);
      Dz.setMomentumVertexErrorMatrix(error);
      particles.appendNew(Dz);
    }
    /** clear datastore */
    void TearDown() override
    {
      DataStore::Instance().reset();
    }
  };

  TEST_F(ParameterVariableTest, MassDifference)
  {
    StoreArray<Particle> particles{};
    const Particle* newDz = particles[2];

    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("massDifference(0)")->function(newDz)), 1.72435668);
    EXPECT_TRUE(std::isnan(std::get<double>(Manager::Instance().getVariable("massDifference(2)")->function(newDz))));
  }

  TEST_F(ParameterVariableTest, MassDifferenceError)
  {
    StoreArray<Particle> particles{};
    const Particle* newDz = particles[2];

    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("massDifferenceError(0)")->function(newDz)), 2.6692181);
    EXPECT_TRUE(std::isnan(std::get<double>(Manager::Instance().getVariable("massDifferenceError(2)")->function(newDz))));
  }

  TEST_F(ParameterVariableTest, MassDifferenceSignificance)
  {
    StoreArray<Particle> particles{};
    const Particle* newDz = particles[2];

    EXPECT_NEAR(std::get<double>(Manager::Instance().getVariable("massDifferenceSignificance(0)")->function(newDz)), -0.000338, 5e-7);
    EXPECT_TRUE(std::isnan(std::get<double>(Manager::Instance().getVariable("massDifferenceSignificance(2)")->function(newDz))));
  }

  class PIDVariableTest : public ::testing::Test {
  protected:
    /** register store arrays. */
    void SetUp() override
    {
      DataStore::Instance().setInitializeActive(true);
      StoreArray<TrackFitResult> tfrs;
      StoreArray<MCParticle> mcparticles;
      StoreArray<PIDLikelihood> likelihood;
      StoreArray<Particle> particles;
      StoreArray<Track> tracks;
      tfrs.registerInDataStore();
      mcparticles.registerInDataStore();
      likelihood.registerInDataStore();
      particles.registerInDataStore();
      tracks.registerInDataStore();
      particles.registerRelationTo(likelihood);
      tracks.registerRelationTo(likelihood);
      DataStore::Instance().setInitializeActive(false);
    }

    /** clear datastore */
    void TearDown() override
    {
      DataStore::Instance().reset();
    }
  };

  TEST_F(PIDVariableTest, LogLikelihood)
  {
    StoreArray<PIDLikelihood> likelihood;
    StoreArray<Particle> particles;
    StoreArray<Track> tracks;
    StoreArray<TrackFitResult> tfrs;

    // create tracks and trackFitResutls
    TRandom3 generator;
    const float pValue = 0.5;
    const float bField = 1.5;
    const int charge = 1;
    TMatrixDSym cov6(6);
    // Generate a random put orthogonal pair of vectors in the r-phi plane
    ROOT::Math::Cartesian2D d(generator.Uniform(-1, 1), generator.Uniform(-1, 1));
    ROOT::Math::Cartesian2D pt(generator.Uniform(-1, 1), generator.Uniform(-1, 1));
    d.SetXY(d.X(), -(d.X()*pt.X()) / pt.Y());
    // Add a random z component
    ROOT::Math::XYZVector position(d.X(), d.Y(), generator.Uniform(-1, 1));
    ROOT::Math::XYZVector momentum(pt.X(), pt.Y(), generator.Uniform(-1, 1));

    auto CDCValue = static_cast<unsigned long long int>(0x300000000000000);
    tfrs.appendNew(position, momentum, cov6, charge, Const::electron, pValue, bField, CDCValue, 16777215, 0);
    Track mytrack;
    mytrack.setTrackFitResultIndex(Const::electron, 0);
    Track* allTrack = tracks.appendNew(mytrack);
    Track* noSVDTrack = tracks.appendNew(mytrack);
    Track* noPIDTrack = tracks.appendNew(mytrack);
    Track* dEdxTrack = tracks.appendNew(mytrack);

    // Fill by hand likelihood values for all the detectors and hypothesis
    // This is clearly not a physical case, since a particle cannot leave good
    // signals in both TOP and ARICH
    auto* lAll = likelihood.appendNew();
    lAll->setLogLikelihood(Const::TOP, Const::electron, 0.18);
    lAll->setLogLikelihood(Const::ARICH, Const::electron, 0.16);
    lAll->setLogLikelihood(Const::ECL, Const::electron, 0.14);
    lAll->setLogLikelihood(Const::CDC, Const::electron, 0.12);
    lAll->setLogLikelihood(Const::SVD, Const::electron, 0.1);
    lAll->setLogLikelihood(Const::KLM, Const::electron, 0.01);

    lAll->setLogLikelihood(Const::TOP, Const::muon, 0.5);
    lAll->setLogLikelihood(Const::ARICH, Const::muon, 0.52);
    lAll->setLogLikelihood(Const::ECL, Const::muon, 0.54);
    lAll->setLogLikelihood(Const::CDC, Const::muon, 0.56);
    lAll->setLogLikelihood(Const::SVD, Const::muon, 0.58);
    lAll->setLogLikelihood(Const::KLM, Const::muon, 0.8);

    lAll->setLogLikelihood(Const::TOP, Const::pion, 0.2);
    lAll->setLogLikelihood(Const::ARICH, Const::pion, 0.22);
    lAll->setLogLikelihood(Const::ECL, Const::pion, 0.24);
    lAll->setLogLikelihood(Const::CDC, Const::pion, 0.26);
    lAll->setLogLikelihood(Const::SVD, Const::pion, 0.28);
    lAll->setLogLikelihood(Const::KLM, Const::pion, 0.2);

    lAll->setLogLikelihood(Const::TOP, Const::kaon, 0.3);
    lAll->setLogLikelihood(Const::ARICH, Const::kaon, 0.32);
    lAll->setLogLikelihood(Const::ECL, Const::kaon, 0.34);
    lAll->setLogLikelihood(Const::CDC, Const::kaon, 0.36);
    lAll->setLogLikelihood(Const::SVD, Const::kaon, 0.38);
    lAll->setLogLikelihood(Const::KLM, Const::kaon, 0.2);

    lAll->setLogLikelihood(Const::TOP, Const::proton, 0.4);
    lAll->setLogLikelihood(Const::ARICH, Const::proton, 0.42);
    lAll->setLogLikelihood(Const::ECL, Const::proton, 0.44);
    lAll->setLogLikelihood(Const::CDC, Const::proton, 0.46);
    lAll->setLogLikelihood(Const::SVD, Const::proton, 0.48);
    lAll->setLogLikelihood(Const::KLM, Const::proton, 0.02);

    lAll->setLogLikelihood(Const::TOP, Const::deuteron, 0.6);
    lAll->setLogLikelihood(Const::ARICH, Const::deuteron, 0.62);
    lAll->setLogLikelihood(Const::ECL, Const::deuteron, 0.64);
    lAll->setLogLikelihood(Const::CDC, Const::deuteron, 0.66);
    lAll->setLogLikelihood(Const::SVD, Const::deuteron, 0.68);
    lAll->setLogLikelihood(Const::KLM, Const::deuteron, 0.02);

    // Likelihoods for all detectors but SVD
    auto* lAllNoSVD = likelihood.appendNew();

    for (const auto& det : Const::PIDDetectorSet::set()) {
      for (const auto& hypo : Const::chargedStableSet) {
        if (det != Const::SVD) {
          lAllNoSVD->setLogLikelihood(det, hypo, lAll->getLogL(hypo, det));
        }
      }
    }

    // Likelihoods for a dEdx only case
    auto* ldEdx = likelihood.appendNew();
    ldEdx->setLogLikelihood(Const::CDC, Const::electron, 0.12);
    ldEdx->setLogLikelihood(Const::SVD, Const::electron, 0.1);

    ldEdx->setLogLikelihood(Const::CDC, Const::pion, 0.26);
    ldEdx->setLogLikelihood(Const::SVD, Const::pion, 0.28);

    ldEdx->setLogLikelihood(Const::CDC, Const::kaon, 0.36);
    ldEdx->setLogLikelihood(Const::SVD, Const::kaon, 0.38);

    ldEdx->setLogLikelihood(Const::CDC, Const::proton, 0.46);
    ldEdx->setLogLikelihood(Const::SVD, Const::proton, 0.48);

    ldEdx->setLogLikelihood(Const::CDC, Const::muon, 0.56);
    ldEdx->setLogLikelihood(Const::SVD, Const::muon, 0.58);

    ldEdx->setLogLikelihood(Const::CDC, Const::deuteron, 0.66);
    ldEdx->setLogLikelihood(Const::SVD, Const::deuteron, 0.68);

    allTrack->addRelationTo(lAll);
    noSVDTrack->addRelationTo(lAllNoSVD);
    dEdxTrack->addRelationTo(ldEdx);

    // Table with the sum(LogL) for several cases
    //      All   dEdx  AllNoSVD
    // e    0.71  0.22  0.61
    // mu   3.5   1.14  2.92
    // pi   1.4   0.54  1.12
    // k    1.9   0.74  1.52
    // p    2.22  0.94  1.74
    // d    3.22  1.34  2.54

    auto* particleAll = particles.appendNew(allTrack, Const::pion);
    const auto* particleNoSVD = particles.appendNew(noSVDTrack, Const::pion);
    auto* particledEdx = particles.appendNew(dEdxTrack, Const::pion);
    auto* particleNoID = particles.appendNew(noPIDTrack, Const::pion);

    double numsumexp = std::exp(0.71) + std::exp(3.5) + std::exp(1.4) + std::exp(1.9) + std::exp(2.22) + std::exp(3.22);
    double numsumexp_noSVD = std::exp(0.61) + std::exp(2.92) + std::exp(1.12) + std::exp(1.52) + std::exp(1.74) + std::exp(2.54);

    // Basic PID quantities. Currently just wrappers for global probability.
    EXPECT_FLOAT_EQ(electronID(particleAll), std::exp(0.71) / numsumexp);
    EXPECT_FLOAT_EQ(muonID(particleAll),     std::exp(3.5) / numsumexp);
    EXPECT_FLOAT_EQ(pionID(particleAll),     std::exp(1.4) / numsumexp);
    EXPECT_FLOAT_EQ(kaonID(particleAll),     std::exp(1.9) / numsumexp);
    EXPECT_FLOAT_EQ(protonID(particleAll),   std::exp(2.22) / numsumexp);
    EXPECT_FLOAT_EQ(deuteronID(particleAll), std::exp(3.22) / numsumexp);

    // smart PID that takes the hypothesis into account
    const auto* particleElectron = particles.appendNew(allTrack, Const::electron);
    const auto* particleMuon = particles.appendNew(allTrack, Const::muon);
    const auto* particleKaon = particles.appendNew(allTrack, Const::kaon);
    const auto* particleProton = particles.appendNew(allTrack, Const::proton);
    const auto* particleDeuteron = particles.appendNew(allTrack, Const::deuteron);

    EXPECT_FLOAT_EQ(particleID(particleAll), std::exp(1.4) / numsumexp); // there's already a pion
    EXPECT_FLOAT_EQ(particleID(particleElectron), std::exp(0.71) / numsumexp);
    EXPECT_FLOAT_EQ(particleID(particleMuon), std::exp(3.5) / numsumexp);
    EXPECT_FLOAT_EQ(particleID(particleKaon), std::exp(1.9) / numsumexp);
    EXPECT_FLOAT_EQ(particleID(particleProton),   std::exp(2.22) / numsumexp);
    EXPECT_FLOAT_EQ(particleID(particleDeuteron), std::exp(3.22) / numsumexp);

    // TEMP: PID w/o the SVD.
    EXPECT_FLOAT_EQ(electronID_noSVD(particleNoSVD), std::exp(0.61) / numsumexp_noSVD);
    EXPECT_FLOAT_EQ(muonID_noSVD(particleNoSVD), std::exp(2.92) / numsumexp_noSVD);
    EXPECT_FLOAT_EQ(pionID_noSVD(particleNoSVD), std::exp(1.12) / numsumexp_noSVD);
    EXPECT_FLOAT_EQ(kaonID_noSVD(particleNoSVD), std::exp(1.52) / numsumexp_noSVD);
    EXPECT_FLOAT_EQ(protonID_noSVD(particleNoSVD), std::exp(1.74) / numsumexp_noSVD);
    EXPECT_FLOAT_EQ(deuteronID_noSVD(particleNoSVD), std::exp(2.54) / numsumexp_noSVD);

    // Binary PID
    std::vector<double> v_pi_K {211., 321.};
    std::vector<double> v_pi_p {211., 2212.};
    std::vector<double> v_K_p {321., 2212.};
    EXPECT_FLOAT_EQ(binaryPID(particleAll, v_pi_K), std::exp(1.4) / (std::exp(1.4) + std::exp(1.9)));
    EXPECT_FLOAT_EQ(binaryPID(particleAll, v_pi_p), std::exp(1.4) / (std::exp(1.4) + std::exp(2.22)));
    EXPECT_FLOAT_EQ(binaryPID(particleAll, v_K_p), std::exp(1.9) / (std::exp(1.9) + std::exp(2.22)));

    // Check what happens if no Likelihood is available
    EXPECT_TRUE(std::isnan(electronID(particleNoID)));
    EXPECT_TRUE(std::isnan(muonID(particleNoID)));
    EXPECT_TRUE(std::isnan(pionID(particleNoID)));
    EXPECT_TRUE(std::isnan(kaonID(particleNoID)));
    EXPECT_TRUE(std::isnan(protonID(particleNoID)));
    EXPECT_TRUE(std::isnan(deuteronID(particleNoID)));

    //expert stuff: LogL values
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidLogLikelihoodValueExpert(11, TOP)")->function(particleAll)),
                    0.18);
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidLogLikelihoodValueExpert(11, ALL)")->function(particleAll)),
                    0.71);
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidLogLikelihoodValueExpert(2212, TOP, CDC)")->function(
                                       particleAll)), 0.86);

    // global probability
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(1000010020, ALL)")->function(particleAll)),
                    std::exp(3.22) / numsumexp);
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(2212, ALL)")->function(particleAll)),
                    std::exp(2.22) / numsumexp);
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(211, ALL)")->function(particleAll)),
                    std::exp(1.4) / numsumexp);
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(321, ALL)")->function(particleAll)),
                    std::exp(1.9) / numsumexp);
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(13, ALL)")->function(particleAll)),
                    std::exp(3.5) / numsumexp);
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(11, ALL)")->function(particleAll)),
                    std::exp(0.71) / numsumexp);
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(211, ALL)")->function(particledEdx)),
                    std::exp(0.54) / (std::exp(0.22) + std::exp(1.14) + std::exp(0.54) + std::exp(0.74) + std::exp(0.94) + std::exp(1.34)));
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(211, ALL)")->function(particledEdx)),
                    std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(211, CDC, SVD)")->function(particleAll)));
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(211, CDC)")->function(particledEdx)),
                    std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(211, CDC)")->function(particleAll)));
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidProbabilityExpert(321, CDC)")->function(particleAll)),
                    std::exp(0.36) / (std::exp(0.12) + std::exp(0.26) + std::exp(0.36) + std::exp(0.46) + std::exp(0.56) + std::exp(0.66)));

    // binary probability
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidPairProbabilityExpert(321, 2212, ALL)")->function(
                                       particleAll)),
                    1.0 / (1.0 + std::exp(2.22 - 1.9)));
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidPairProbabilityExpert(321, 2212, ALL)")->function(
                                       particledEdx)),
                    1.0 / (1.0 + std::exp(0.94 - 0.74)));
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidPairProbabilityExpert(321, 2212, CDC, SVD)")->function(
                                       particleAll)),
                    1.0 / (1.0 + std::exp(0.94 - 0.74)));

    // No likelihood available
    EXPECT_TRUE(std::isnan(std::get<double>(Manager::Instance().getVariable("pidPairProbabilityExpert(321, 2212, KLM)")->function(
                                              particledEdx))));
    EXPECT_TRUE(std::isnan(std::get<double>(Manager::Instance().getVariable("pidLogLikelihoodValueExpert(11, TOP, CDC, SVD)")->function(
                                              particleNoID))));
    EXPECT_TRUE(std::isnan(std::get<double>(Manager::Instance().getVariable("pidLogLikelihoodValueExpert(11, TOP)")->function(
                                              particledEdx))));
    EXPECT_TRUE(std::isnan(std::get<double>(Manager::Instance().getVariable("pidPairProbabilityExpert(321, 2212, KLM)")->function(
                                              particledEdx))));
    EXPECT_TRUE(std::isnan(std::get<double>
                           (Manager::Instance().getVariable("pidPairProbabilityExpert(321, 2212, ECL, TOP, ARICH)")->function(
                              particledEdx))));
    EXPECT_FALSE(std::isnan(std::get<double>
                            (Manager::Instance().getVariable("pidPairProbabilityExpert(321, 2212, ECL, TOP, ARICH, SVD)")->function(
                               particledEdx))));
    //Mostlikely PDG tests:
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidMostLikelyPDG()")->function(particledEdx)), 1.00001e+09);
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidMostLikelyPDG(0.5, 0.1, 0.1, 0.1, 0.1, 0.1)")->function(
                                       particledEdx)),
                    Const::electron.getPDGCode());
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidMostLikelyPDG(0.1, 0.5, 0.1, 0.1, 0.1, 0.1)")->function(
                                       particledEdx)),
                    Const::muon.getPDGCode());
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidMostLikelyPDG(0.1, 0.1, 0.5, 0.1, 0.1, 0.1)")->function(
                                       particledEdx)),
                    Const::pion.getPDGCode());
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidMostLikelyPDG(0.1, 0.1, 0.1, 0.5, 0.1, 0.1)")->function(
                                       particledEdx)),
                    Const::kaon.getPDGCode());
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidMostLikelyPDG(0.1, 0.1, 0.1, 0.1, 0.5, 0.1)")->function(
                                       particledEdx)),
                    Const::proton.getPDGCode());
    EXPECT_FLOAT_EQ(std::get<double>(Manager::Instance().getVariable("pidMostLikelyPDG(0, 1., 0, 0, 0, 0)")->function(particledEdx)),
                    Const::muon.getPDGCode());
  }

  TEST_F(PIDVariableTest, MissingLikelihood)
  {
    StoreArray<PIDLikelihood> likelihood;
    StoreArray<Particle> particles;
    StoreArray<Track> tracks;
    StoreArray<TrackFitResult> tfrs;

    // create tracks and trackFitResutls
    TRandom3 generator;
    const float pValue = 0.5;
    const float bField = 1.5;
    const int charge = 1;
    TMatrixDSym cov6(6);
    // Generate a random put orthogonal pair of vectors in the r-phi plane
    ROOT::Math::Cartesian2D d(generator.Uniform(-1, 1), generator.Uniform(-1, 1));
    ROOT::Math::Cartesian2D pt(generator.Uniform(-1, 1), generator.Uniform(-1, 1));
    d.SetXY(d.X(), -(d.X()*pt.X()) / pt.Y());
    // Add a random z component
    ROOT::Math::XYZVector position(d.X(), d.Y(), generator.Uniform(-1, 1));
    ROOT::Math::XYZVector momentum(pt.X(), pt.Y(), generator.Uniform(-1, 1));

    auto CDCValue = static_cast<unsigned long long int>(0x300000000000000);
    tfrs.appendNew(position, momentum, cov6, charge, Const::electron, pValue, bField, CDCValue, 16777215, 0);
    Track mytrack;
    mytrack.setTrackFitResultIndex(Const::electron, 0);
    Track* savedTrack1 = tracks.appendNew(mytrack);
    Track* savedTrack2 = tracks.appendNew(mytrack);
    Track* savedTrack3 = tracks.appendNew(mytrack);
    Track* savedTrack4 = tracks.appendNew(mytrack);

    auto* l1 = likelihood.appendNew();
    l1->setLogLikelihood(Const::TOP, Const::electron, 0.18);
    l1->setLogLikelihood(Const::ECL, Const::electron, 0.14);
    savedTrack1->addRelationTo(l1);

    auto* electron = particles.appendNew(savedTrack1, Const::electron);

    auto* l2 = likelihood.appendNew();
    l2->setLogLikelihood(Const::TOP, Const::pion, 0.2);
    l2->setLogLikelihood(Const::ARICH, Const::pion, 0.22);
    l2->setLogLikelihood(Const::ECL, Const::pion, 0.24);
    l2->setLogLikelihood(Const::CDC, Const::pion, 0.26);
    l2->setLogLikelihood(Const::SVD, Const::pion, 0.28);
    savedTrack2->addRelationTo(l2);

    auto* pion = particles.appendNew(savedTrack2, Const::pion);

    auto* l3 = likelihood.appendNew();
    l3->setLogLikelihood(Const::TOP, Const::kaon, 0.3);
    l3->setLogLikelihood(Const::ARICH, Const::kaon, 0.32);
    savedTrack3->addRelationTo(l3);

    auto* kaon = particles.appendNew(savedTrack3, Const::kaon);

    auto* l4 = likelihood.appendNew();
    l4->setLogLikelihood(Const::ARICH, Const::proton, 0.42);
    l4->setLogLikelihood(Const::ECL, Const::proton, 0.44);
    l4->setLogLikelihood(Const::CDC, Const::proton, 0.46);
    l4->setLogLikelihood(Const::SVD, Const::proton, 0.48);
    savedTrack4->addRelationTo(l4);

    auto* proton = particles.appendNew(savedTrack4, Const::proton);

    const Manager::Var* varMissECL = Manager::Instance().getVariable("pidMissingProbabilityExpert(ECL)");
    const Manager::Var* varMissTOP = Manager::Instance().getVariable("pidMissingProbabilityExpert(TOP)");
    const Manager::Var* varMissARICH = Manager::Instance().getVariable("pidMissingProbabilityExpert(ARICH)");


    EXPECT_FLOAT_EQ(std::get<double>(varMissTOP->function(electron)), 0.0);
    EXPECT_FLOAT_EQ(std::get<double>(varMissTOP->function(pion)), 0.0);
    EXPECT_FLOAT_EQ(std::get<double>(varMissTOP->function(kaon)), 0.0);
    EXPECT_FLOAT_EQ(std::get<double>(varMissTOP->function(proton)), 1.0);

    EXPECT_FLOAT_EQ(std::get<double>(varMissARICH->function(electron)), 1.0);
    EXPECT_FLOAT_EQ(std::get<double>(varMissARICH->function(pion)), 0.0);
    EXPECT_FLOAT_EQ(std::get<double>(varMissARICH->function(kaon)), 0.0);
    EXPECT_FLOAT_EQ(std::get<double>(varMissARICH->function(proton)), 0.0);

    EXPECT_FLOAT_EQ(std::get<double>(varMissECL->function(electron)), 0.0);
    EXPECT_FLOAT_EQ(std::get<double>(varMissECL->function(pion)), 0.0);
    EXPECT_FLOAT_EQ(std::get<double>(varMissECL->function(kaon)), 1.0);
    EXPECT_FLOAT_EQ(std::get<double>(varMissECL->function(proton)), 0.0);
  }

  class FlightInfoTest : public ::testing::Test {
  protected:
    /** register Particle array + ParticleExtraInfoMap object. */
    void SetUp() override
    {
      DataStore::Instance().setInitializeActive(true);
      StoreArray<Particle>().registerInDataStore();
      StoreArray<MCParticle>().registerInDataStore();
      StoreArray<MCParticle> mcParticles;
      StoreArray<Particle> particles;
      particles.registerRelationTo(mcParticles);
      StoreObjPtr<ParticleExtraInfoMap>().registerInDataStore();
      DataStore::Instance().setInitializeActive(false);


      // Insert MC particle logic here
      MCParticle mcKs;
      mcKs.setPDG(Const::Kshort.getPDGCode());
      mcKs.setProductionVertex(1.0, 1.0, 0.0);
      mcKs.setDecayVertex(4.0, 5.0, 0.0);
      mcKs.setProductionTime(0);
      mcKs.setMassFromPDG();
      mcKs.setMomentum(1.164, 1.55200, 0);
      float decayTime = 5 * mcKs.getMass() / mcKs.getEnergy();
      mcKs.setDecayTime(decayTime);
      mcKs.setStatus(MCParticle::c_PrimaryParticle);
      const MCParticle* newMCKs = mcParticles.appendNew(mcKs);



      MCParticle mcDp;
      mcDp.setPDG(411);
      mcDp.setDecayVertex(1.0, 1.0, 0.0);
      mcDp.setMassFromPDG();
      mcDp.setStatus(MCParticle::c_PrimaryParticle);
      const MCParticle* newMCDp = mcParticles.appendNew(mcDp);

      // Insert Reco particle logic here
      PxPyPzEVector momentum;
      TMatrixFSym error(7);
      error.Zero();
      error(0, 0) = 0.05;
      error(1, 1) = 0.2;
      error(2, 2) = 0.4;
      error(3, 3) = 0.01;
      error(4, 4) = 0.04;
      error(5, 5) = 0.00875;
      error(6, 6) = 0.01;
      Particle pi(PxPyPzEVector(1.59607, 1.19705, 0, 2), 211);
      momentum += pi.get4Vector();
      const Particle* newpi = particles.appendNew(pi);


      Particle Ks(PxPyPzEVector(1.164, 1.55200, 0, 2), 310, Particle::c_Unflavored, Particle::c_Composite, 0);
      Ks.setVertex(XYZVector(4.0, 5.0, 0.0));
      Ks.setMomentumVertexErrorMatrix(error);   // (order: px,py,pz,E,x,y,z)
      momentum += Ks.get4Vector();
      Ks.addExtraInfo("prodVertX", 1.0);
      Ks.addExtraInfo("prodVertY", 1.0);
      Ks.addExtraInfo("prodVertZ", 0.0);
      Ks.addExtraInfo("prodVertSxx", 0.04);
      Ks.addExtraInfo("prodVertSxy", 0.0);
      Ks.addExtraInfo("prodVertSxz", 0.0);
      Ks.addExtraInfo("prodVertSyx", 0.0);
      Ks.addExtraInfo("prodVertSyy", 0.00875);
      Ks.addExtraInfo("prodVertSyz", 0.0);
      Ks.addExtraInfo("prodVertSzx", 0.0);
      Ks.addExtraInfo("prodVertSzy", 0.0);
      Ks.addExtraInfo("prodVertSzz", 0.01);
      const Particle* newKs = particles.appendNew(Ks);
      newKs->addRelationTo(newMCKs);


      Particle Dp(momentum, 411, Particle::c_Flavored, Particle::c_Composite, 0);
      Dp.appendDaughter(newpi);
      Dp.appendDaughter(newKs);
      XYZVector motherVtx(1.0, 1.0, 0.0);
      Dp.setVertex(motherVtx);
      Dp.setMomentumVertexErrorMatrix(error);   // (order: px,py,pz,E,x,y,z)
      Dp.addExtraInfo("prodVertX", 0.0);
      Dp.addExtraInfo("prodVertY", 1.0);
      Dp.addExtraInfo("prodVertZ", -2.0);
      Dp.addExtraInfo("prodVertSxx", 0.04);
      Dp.addExtraInfo("prodVertSxy", 0.0);
      Dp.addExtraInfo("prodVertSxz", 0.0);
      Dp.addExtraInfo("prodVertSyx", 0.0);
      Dp.addExtraInfo("prodVertSyy", 0.01);
      Dp.addExtraInfo("prodVertSyz", 0.0);
      Dp.addExtraInfo("prodVertSzx", 0.0);
      Dp.addExtraInfo("prodVertSzy", 0.0);
      Dp.addExtraInfo("prodVertSzz", 0.1575);
      const Particle* newDp = particles.appendNew(Dp);
      newDp->addRelationTo(newMCDp);

    }

    /** clear datastore */
    void TearDown() override
    {
      DataStore::Instance().reset();
    }
  };
  TEST_F(FlightInfoTest, flightDistance)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[1]; //  Ks had flight distance of 5 cm

    const Manager::Var* var = Manager::Instance().getVariable("flightDistance");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 5.0);
  }
  TEST_F(FlightInfoTest, flightDistanceErr)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[1]; //  Ks had flight distance of 5 cm

    const Manager::Var* var = Manager::Instance().getVariable("flightDistanceErr");
    ASSERT_NE(var, nullptr);
    EXPECT_GT(std::get<double>(var->function(newKs)), 0.0);
  }
  TEST_F(FlightInfoTest, flightTime)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[1]; //  Ks had flight time of 0.0427 us (t = d/c * m/p)

    const Manager::Var* var = Manager::Instance().getVariable("flightTime");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 5.0 / Const::speedOfLight * newKs->getPDGMass() / newKs->getP());
  }

  TEST_F(FlightInfoTest, flightTimeErr)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[1]; //  Ks should have positive flight distance uncertainty

    const Manager::Var* var = Manager::Instance().getVariable("flightTimeErr");
    ASSERT_NE(var, nullptr);
    EXPECT_GT(std::get<double>(var->function(newKs)), 0.0);
  }

  TEST_F(FlightInfoTest, flightDistanceOfDaughter)
  {
    StoreArray<Particle> particles{};
    const Particle* newDp = particles[2]; // Get D+, its daughter Ks had flight distance of 5 cm

    const Manager::Var* var = Manager::Instance().getVariable("flightDistanceOfDaughter(1)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newDp)), 5.0);

    var = Manager::Instance().getVariable("flightDistanceOfDaughter(3)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(newDp))));
  }
  TEST_F(FlightInfoTest, flightDistanceOfDaughterErr)
  {
    StoreArray<Particle> particles{};
    const Particle* newDp = particles[2]; // Get D+, its daughter Ks should have positive flight distance uncertainty

    const Manager::Var* var = Manager::Instance().getVariable("flightDistanceOfDaughterErr(1)");
    ASSERT_NE(var, nullptr);
    EXPECT_GT(std::get<double>(var->function(newDp)), 0.0);

    var = Manager::Instance().getVariable("flightDistanceOfDaughterErr(3)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(newDp))));
  }
  TEST_F(FlightInfoTest, flightTimeOfDaughter)
  {
    StoreArray<Particle> particles{};
    const Particle* newDp = particles[2]; // Get D+, its daughter Ks had flight time of 0.0427 us (t = d/c * m/p)

    const Manager::Var* var = Manager::Instance().getVariable("flightTimeOfDaughter(1)");
    ASSERT_NE(var, nullptr);
    const Particle* Ks = newDp->getDaughter(1);

    EXPECT_FLOAT_EQ(std::get<double>(var->function(newDp)), 5.0 / Const::speedOfLight * Ks->getPDGMass() / Ks->getP());

    var = Manager::Instance().getVariable("flightTimeOfDaughter(3)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(newDp))));
  }
  TEST_F(FlightInfoTest, flightTimeOfDaughterErr)
  {
    StoreArray<Particle> particles{};
    const Particle* newDp = particles[2]; // Get D+, its daughter Ks should have positive flight time uncertainty

    const Manager::Var* var = Manager::Instance().getVariable("flightTimeOfDaughterErr(1)");
    ASSERT_NE(var, nullptr);
    EXPECT_GT(std::get<double>(var->function(newDp)), 0.0);

    var = Manager::Instance().getVariable("flightTimeOfDaughterErr(3)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(newDp))));
  }
  TEST_F(FlightInfoTest, mcFlightDistanceOfDaughter)
  {
    StoreArray<Particle> particles{};
    const Particle* newDp = particles[2]; // Get D+, its daughter Ks had flight distance of 5 cm

    const Manager::Var* var = Manager::Instance().getVariable("mcFlightDistanceOfDaughter(1)");
    ASSERT_NE(var, nullptr);

    EXPECT_FLOAT_EQ(std::get<double>(var->function(newDp)), 5.0);

    var = Manager::Instance().getVariable("mcFlightDistanceOfDaughter(3)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(newDp))));
  }
  TEST_F(FlightInfoTest, mcFlightTimeOfDaughter)
  {
    StoreArray<Particle> particles{};
    const Particle* newDp = particles[2]; // Get D+, its daughter Ks had flight time of 0.0427 us (t = d/c * m/p)

    const Manager::Var* var = Manager::Instance().getVariable("mcFlightTimeOfDaughter(1)");
    ASSERT_NE(var, nullptr);
    const auto* Ks = newDp->getDaughter(1)->getRelatedTo<MCParticle>();
    //    double p = Ks->getMomentum().Mag();
    //    EXPECT_FLOAT_EQ(std::get<double>(var->function(newDp)), 5.0 / Const::speedOfLight * Ks->getMass() / p);

    EXPECT_FLOAT_EQ(std::get<double>(var->function(newDp)), Ks->getLifetime() / Ks->getEnergy()*Ks->getMass());

    var = Manager::Instance().getVariable("mcFlightTimeOfDaughter(3)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(newDp))));
  }

  TEST_F(FlightInfoTest, vertexDistance)
  {
    StoreArray<Particle> particles{};
    const Particle* newKS = particles[1]; // Get KS, as it has both a production and decay vertex

    const Manager::Var* var = Manager::Instance().getVariable("vertexDistance");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKS)), 5.0);
  }

  TEST_F(FlightInfoTest, vertexDistanceError)
  {
    StoreArray<Particle> particles{};
    const Particle* newKS = particles[1]; // Get KS, as it has both a production and decay vertex

    const Manager::Var* var = Manager::Instance().getVariable("vertexDistanceErr");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKS)), 0.2);
  }

  TEST_F(FlightInfoTest, vertexDistanceSignificance)
  {
    StoreArray<Particle> particles{};
    const Particle* newKS = particles[1]; // Get KS, as it has both a production and decay vertex

    const Manager::Var* var = Manager::Instance().getVariable("vertexDistanceSignificance");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKS)), 25);
  }

  TEST_F(FlightInfoTest, vertexDistanceTreeFitter)
  {
    StoreArray<Particle> particles{};
    // TreeFitter stores the production vertex as prodVertex[XYZ] instead of prodVert[XYZ]
    Particle KScopy(*particles[1]);
    KScopy.removeExtraInfo();
    Particle* KS = particles.appendNew(KScopy);
    KS->addExtraInfo("prodVertexX", 1.0);
    KS->addExtraInfo("prodVertexY", 1.0);
    KS->addExtraInfo("prodVertexZ", 0.0);
    KS->addExtraInfo("prodVertSxx", 0.04);
    KS->addExtraInfo("prodVertSyy", 0.00875);
    KS->addExtraInfo("prodVertSzz", 0.01);

    const Manager::Var* var = Manager::Instance().getVariable("vertexDistance");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(KS)), 5.0);
    var = Manager::Instance().getVariable("vertexDistanceErr");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(KS))));
    var = Manager::Instance().getVariable("vertexDistanceSignificance");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(KS))));
  }

  TEST_F(FlightInfoTest, vertexDistanceTreeFitterHead)
  {
    StoreArray<Particle> particles{};
    // TreeFitter stores no production vertex covariance for the tree head
    Particle KScopy(*particles[1]);
    KScopy.removeExtraInfo();
    Particle* KS = particles.appendNew(KScopy);
    KS->addExtraInfo("prodVertexX", 1.0);
    KS->addExtraInfo("prodVertexY", 1.0);
    KS->addExtraInfo("prodVertexZ", 0.0);

    const Manager::Var* var = Manager::Instance().getVariable("vertexDistance");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(KS)), 5.0);
    var = Manager::Instance().getVariable("vertexDistanceErr");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(KS))));
    var = Manager::Instance().getVariable("vertexDistanceSignificance");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(KS))));
  }

  TEST_F(FlightInfoTest, vertexDistanceOfDaughter)
  {
    StoreArray<Particle> particles{};
    const Particle* newDp = particles[2]; // Get D+, its daughter KS has both a production and decay vertex

    const Manager::Var* var = Manager::Instance().getVariable("vertexDistanceOfDaughter(1, 0)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newDp)), 5.0);

    var = Manager::Instance().getVariable("vertexDistanceOfDaughter(1)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newDp)), 6.0);

    var = Manager::Instance().getVariable("vertexDistanceOfDaughter(2)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(newDp))));
  }

  TEST_F(FlightInfoTest, vertexDistanceOfDaughterIncompleteProdVertex)
  {
    StoreArray<Particle> particles{};
    // TreeFitter with originDimension=2 stores production X/Y but no Z
    Particle DpCopy(*particles[2]);
    DpCopy.removeExtraInfo();
    Particle* Dp = particles.appendNew(DpCopy);
    Dp->addExtraInfo("prodVertexX", 1.0);
    Dp->addExtraInfo("prodVertexY", 1.0);

    const Manager::Var* var = Manager::Instance().getVariable("vertexDistanceOfDaughter(1)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(Dp))));
    var = Manager::Instance().getVariable("vertexDistanceOfDaughterErr(1)");
    ASSERT_NE(var, nullptr);
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(Dp))));
  }

  TEST_F(FlightInfoTest, vertexDistanceOfDaughterError)
  {
    StoreArray<Particle> particles{};
    const Particle* newDp = particles[2]; // Get D+, its daughter KS has both a production and decay vertex

    const Manager::Var* var = Manager::Instance().getVariable("vertexDistanceOfDaughterErr(1, 0)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newDp)), 0.2);

    var = Manager::Instance().getVariable("vertexDistanceOfDaughterErr(1)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newDp)), 0.25);
  }

  TEST_F(FlightInfoTest, vertexDistanceOfDaughterSignificance)
  {
    StoreArray<Particle> particles{};
    const Particle* newDp = particles[2]; // Get D+, its daughter KS has both a production and decay vertex

    const Manager::Var* var = Manager::Instance().getVariable("vertexDistanceOfDaughterSignificance(1, 0)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newDp)), 25);

    var = Manager::Instance().getVariable("vertexDistanceOfDaughterSignificance(1)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newDp)), 24);
  }

  class VertexVariablesTest : public ::testing::Test {
  protected:
    /** register Particle array + ParticleExtraInfoMap object. */
    void SetUp() override
    {
      DataStore::Instance().setInitializeActive(true);
      StoreArray<Particle>().registerInDataStore();
      StoreArray<MCParticle>().registerInDataStore();
      StoreArray<MCParticle> mcParticles;
      StoreArray<Particle> particles;
      particles.registerRelationTo(mcParticles);
      StoreObjPtr<ParticleExtraInfoMap>().registerInDataStore();
      DataStore::Instance().setInitializeActive(false);


      // Insert MC particle logic here
      MCParticle mcKs;
      mcKs.setPDG(Const::Kshort.getPDGCode());
      mcKs.setDecayVertex(4.0, 5.0, 0.0);
      mcKs.setProductionVertex(1.0, 2.0, 3.0);
      mcKs.setMassFromPDG();
      mcKs.setMomentum(1.164, 1.55200, 0);
      mcKs.setStatus(MCParticle::c_PrimaryParticle);
      const MCParticle* newMCKs = mcParticles.appendNew(mcKs);

      Particle Ks(PxPyPzEVector(1.164, 1.55200, 0, 2), 310);
      Ks.setVertex(XYZVector(4.0, 5.0, 0.0));
      Ks.addExtraInfo("prodVertX", 1.0);
      Ks.addExtraInfo("prodVertY", 2.0);
      Ks.addExtraInfo("prodVertZ", 3.0);
      Ks.addExtraInfo("prodVertSxx", 0.1);
      Ks.addExtraInfo("prodVertSxy", 0.2);
      Ks.addExtraInfo("prodVertSxz", 0.3);
      Ks.addExtraInfo("prodVertSyx", 0.4);
      Ks.addExtraInfo("prodVertSyy", 0.5);
      Ks.addExtraInfo("prodVertSyz", 0.6);
      Ks.addExtraInfo("prodVertSzx", 0.7);
      Ks.addExtraInfo("prodVertSzy", 0.8);
      Ks.addExtraInfo("prodVertSzz", 0.9);
      const Particle* newKs = particles.appendNew(Ks);
      newKs->addRelationTo(newMCKs);
    }

    /** clear datastore */
    void TearDown() override
    {
      DataStore::Instance().reset();
    }
  };

  // MC vertex tests
  TEST_F(VertexVariablesTest, mcDecayVertexX)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had truth decay x is 4.0

    const Manager::Var* var = Manager::Instance().getVariable("mcDecayVertexX");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 4.0);
  }

  TEST_F(VertexVariablesTest, mcDecayVertexY)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had truth decay y is 5.0

    const Manager::Var* var = Manager::Instance().getVariable("mcDecayVertexY");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 5.0);
  }

  TEST_F(VertexVariablesTest, mcDecayVertexZ)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had truth decay z is 0.0

    const Manager::Var* var = Manager::Instance().getVariable("mcDecayVertexZ");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 0.0);
  }


  TEST_F(VertexVariablesTest, mcDecayVertexFromIPDistance)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had truth distance of sqrt(41)

    const Manager::Var* var = Manager::Instance().getVariable("mcDecayVertexFromIPDistance");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), sqrt(4.0 * 4.0 + 5.0 * 5.0));
  }

  TEST_F(VertexVariablesTest, mcDecayVertexRho)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had truth rho of sqrt(41)

    const Manager::Var* var = Manager::Instance().getVariable("mcDecayVertexRho");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), sqrt(4.0 * 4.0 + 5.0 * 5.0));
  }

  TEST_F(VertexVariablesTest, mcProductionVertexX)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had production vertex x of 1.0 cm

    const Manager::Var* var = Manager::Instance().getVariable("mcProductionVertexX");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 1.0);
  }

  TEST_F(VertexVariablesTest, mcProductionVertexY)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had production vertex y of 2.0 cm

    const Manager::Var* var = Manager::Instance().getVariable("mcProductionVertexY");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 2.0);
  }

  TEST_F(VertexVariablesTest, mcProductionVertexZ)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had production vertex z of 3.0 cm

    const Manager::Var* var = Manager::Instance().getVariable("mcProductionVertexZ");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 3.0);
  }

  // Production position tests

  TEST_F(VertexVariablesTest, prodVertexX)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had production vertex x of 1.0 cm

    const Manager::Var* var = Manager::Instance().getVariable("prodVertexX");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 1.0);
  }
  TEST_F(VertexVariablesTest, prodVertexY)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had production vertex y of 2.0 cm

    const Manager::Var* var = Manager::Instance().getVariable("prodVertexY");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 2.0);
  }
  TEST_F(VertexVariablesTest, prodVertexZ)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had production vertex z of 3.0 cm

    const Manager::Var* var = Manager::Instance().getVariable("prodVertexZ");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 3.0);
  }

  // Production Covariance tests

  TEST_F(VertexVariablesTest, prodVertexCov)
  {
    StoreArray<Particle> particles{};
    const Particle* newKs = particles[0]; //  Ks had production vertex covariance xx of .1 cm

    //const Manager::Var* var = Manager::Instance().getVariable("prodVertexCovXX");
    const Manager::Var* var = Manager::Instance().getVariable("prodVertexCov(0,0)");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 0.1);
    var = Manager::Instance().getVariable("prodVertexCov(0,1)");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 0.2);
    var = Manager::Instance().getVariable("prodVertexCov(0,2)");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 0.3);
    var = Manager::Instance().getVariable("prodVertexCov(1,0)");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 0.4);
    var = Manager::Instance().getVariable("prodVertexCov(1,1)");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 0.5);
    var = Manager::Instance().getVariable("prodVertexCov(1,2)");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 0.6);
    var = Manager::Instance().getVariable("prodVertexCov(2,0)");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 0.7);
    var = Manager::Instance().getVariable("prodVertexCov(2,1)");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 0.8);
    var = Manager::Instance().getVariable("prodVertexCov(2,2)");
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), 0.9);
    var = Manager::Instance().getVariable("prodVertexXErr");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), sqrt(0.1));
    var = Manager::Instance().getVariable("prodVertexYErr");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), sqrt(0.5));
    var = Manager::Instance().getVariable("prodVertexZErr");
    ASSERT_NE(var, nullptr);
    EXPECT_FLOAT_EQ(std::get<double>(var->function(newKs)), sqrt(0.9));
  }

  // Tests of ContinuumSuppressionVariables

  TEST_F(MetaVariableTest, KSFWVariables)
  {
    // simple tests that do not require the ROE builder nor the CS builder

    // check that garbage input throws helpful B2FATAL
    EXPECT_B2FATAL(Manager::Instance().getVariable("KSFWVariables(NONSENSE)"));

    // check for NaN if we don't have a CS object for this particle
    StoreArray<Particle> myParticles;
    const Particle* particle_with_no_cs = myParticles.appendNew();
    const Manager::Var* var = Manager::Instance().getVariable("KSFWVariables(mm2)");
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(particle_with_no_cs))));

    // check that FS1 set as third argument, throws a B2ERROR
    EXPECT_B2ERROR(Manager::Instance().getVariable("KSFWVariables(pt_sum, mask, FS1)"));
  }

  TEST_F(MetaVariableTest, CleoConeCS)
  {
    // simple tests that do not require the ROE builder nor the CS builder

    // check that garbage input throws helpful B2FATAL
    EXPECT_B2FATAL(Manager::Instance().getVariable("CleoConeCS(NONSENSE)"));

    // check for NaN if we don't have a CS object for this particle
    StoreArray<Particle> myParticles;
    const Particle* particle_with_no_cs = myParticles.appendNew();
    const Manager::Var* var = Manager::Instance().getVariable("CleoConeCS(0)");
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(particle_with_no_cs))));

    // check that string other than ROE as second argument, which is interpreted as mask name, returns NaN
    var = Manager::Instance().getVariable("CleoConeCS(0, NOTROE)");
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(particle_with_no_cs))));

    // check that ROE set as third argument, throws a B2ERROR
    EXPECT_B2ERROR(Manager::Instance().getVariable("CleoConeCS(0, mask, ROE)"));
  }

  TEST_F(MetaVariableTest, TransformedNetworkOutput)
  {
    // check that garbage input throws helpful B2FATAL
    EXPECT_B2FATAL(Manager::Instance().getVariable("transformedNetworkOutput(NONSENSE)"));

    // check that helpful B2FATAL is thrown if second or third argument is not a double
    EXPECT_B2FATAL(Manager::Instance().getVariable("transformedNetworkOutput(NONEXISTENT, 0, NOTDOUBLE)"));
    EXPECT_B2FATAL(Manager::Instance().getVariable("transformedNetworkOutput(NONEXISTENT, NOTDOUBLE, 1)"));

    // check for NaN if network output variable does not exist (no matter whether particle is provided or not)
    StoreArray<Particle> myParticles;
    const Particle* particle = myParticles.appendNew();
    const Manager::Var* var = Manager::Instance().getVariable("transformedNetworkOutput(NONEXISTENT, 0, 1)");
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(particle))));
    DataStore::Instance().setInitializeActive(true);
    StoreObjPtr<EventExtraInfo> eventExtraInfo;
    eventExtraInfo.registerInDataStore();
    DataStore::Instance().setInitializeActive(false);
    if (not eventExtraInfo.isValid())
      eventExtraInfo.create();
    var = Manager::Instance().getVariable("transformedNetworkOutput(NONEXISTENT, 0, 1)");
    EXPECT_TRUE(std::isnan(std::get<double>(var->function(nullptr))));
  }
}
