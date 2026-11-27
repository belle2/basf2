/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/
#include <gtest/gtest.h>

#include <analysis/VariableManager/Manager.h>
#include <analysis/dataobjects/Particle.h>
#include <analysis/variables/V0DaughterTrackVariables.h>

#include <mdst/dataobjects/Track.h>
#include <mdst/dataobjects/TrackFitResult.h>

#include <framework/datastore/StoreArray.h>
#include <framework/gearbox/Const.h>
#include <framework/utilities/TestHelpers.h>

#include <Math/Vector3D.h>
#include <Math/Vector4D.h>

#include <cmath>
#include <string>
#include <vector>

using namespace Belle2;
using namespace Belle2::Variable;
using namespace ROOT::Math;

namespace {
  /** mother -> [gamma -> (e+ e-), e+] */
  class ConvertedPhotonVariablesTest : public ::testing::Test {
  protected:
    /** build the decay tree */
    void SetUp() override
    {
      DataStore::Instance().setInitializeActive(true);
      StoreArray<TrackFitResult> trackFits;
      StoreArray<Track> tracks;
      StoreArray<Particle> particles;
      trackFits.registerInDataStore();
      tracks.registerInDataStore();
      particles.registerInDataStore();
      DataStore::Instance().setInitializeActive(false);

      m_ePlus = makeTrackParticle(XYZVector(0.1, 0.2, 0.3), XYZVector(0.30, 0.10, 0.20), +1);
      m_eMinus = makeTrackParticle(XYZVector(0.1, 0.2, 0.3), XYZVector(0.25, -0.05, 0.40), -1);
      m_ePlus2 = makeTrackParticle(XYZVector(-0.1, 0.0, 0.1), XYZVector(-0.20, 0.35, -0.10), +1);

      m_gamma = particles.appendNew(m_ePlus->get4Vector() + m_eMinus->get4Vector(), Const::photon.getPDGCode(),
                                    Particle::c_Unflavored,
                                    std::vector<int> {m_ePlus->getArrayIndex(), m_eMinus->getArrayIndex()});
      m_sameSign = particles.appendNew(m_ePlus->get4Vector() + m_ePlus2->get4Vector(), 300553,
                                       Particle::c_Unflavored,
                                       std::vector<int> {m_ePlus->getArrayIndex(), m_ePlus2->getArrayIndex()});
      m_mother = particles.appendNew(m_gamma->get4Vector() + m_ePlus2->get4Vector(), 300553,
                                     Particle::c_Unflavored,
                                     std::vector<int> {m_gamma->getArrayIndex(), m_ePlus2->getArrayIndex()});
    }

    /** clear datastore */
    void TearDown() override
    {
      DataStore::Instance().reset();
    }

    /** create an electron Particle from a new Track */
    const Particle* makeTrackParticle(const XYZVector& position, const XYZVector& momentum, short int charge)
    {
      StoreArray<TrackFitResult> trackFits;
      StoreArray<Track> tracks;
      StoreArray<Particle> particles;
      const TrackFitResult* fit = trackFits.appendNew(position, momentum, TMatrixDSym(6), charge, Const::electron, 0.5, 1.5,
                                                      0, 0, 0);
      Track* track = tracks.appendNew();
      track->setTrackFitResultIndex(Const::electron, fit->getArrayIndex());
      return particles.appendNew(track, Const::electron);
    }

    /** expected converted-photon invariant mass */
    static double expectedMass(const Particle* t1, const Particle* t2)
    {
      double tl1 = t1->getTrackFitResult()->getHelix().getTanLambda();
      double tl2 = t2->getTrackFitResult()->getHelix().getTanLambda();
      double p1 = t1->getMomentumMagnitude(), p2 = t2->getMomentumMagnitude();
      double pt = p1 / std::sqrt(1 + tl1 * tl1) + p2 / std::sqrt(1 + tl2 * tl2);
      double pz = p1 * tl1 / std::sqrt(1 + tl1 * tl1) + p2 * tl2 / std::sqrt(1 + tl2 * tl2);
      double e = std::sqrt(p1 * p1 + Const::electronMass * Const::electronMass)
                 + std::sqrt(p2 * p2 + Const::electronMass * Const::electronMass);
      return std::sqrt(e * e - pt * pt - pz * pz);
    }

    /** evaluate a variable */
    static double eval(const std::string& name, const Particle* particle)
    {
      const Manager::Var* var = Manager::Instance().getVariable(name);
      EXPECT_NE(var, nullptr) << name;
      if (!var) return Const::doubleNaN;
      return std::get<double>(var->function(particle));
    }

    const Particle* m_ePlus = nullptr; /**< e+ */
    const Particle* m_eMinus = nullptr; /**< e- */
    const Particle* m_ePlus2 = nullptr; /**< second e+ */
    const Particle* m_gamma = nullptr; /**< gamma -> (e+ e-) */
    const Particle* m_sameSign = nullptr; /**< (e+ e+) */
    const Particle* m_mother = nullptr; /**< mother */
  };

  TEST_F(ConvertedPhotonVariablesTest, Equivalence)
  {
    double expected = expectedMass(m_ePlus, m_eMinus);
    ASSERT_TRUE(std::isfinite(expected));
    EXPECT_GT(expected, 0);

    double official = eval("convertedPhotonInvariantMass(0, 1)", m_gamma);
    EXPECT_FLOAT_EQ(official, expected);
    EXPECT_DOUBLE_EQ(eval("convertedPhotonInvariantMassNested(0, 1)", m_gamma), official);
    EXPECT_DOUBLE_EQ(eval("convertedPhotonInvariantMassNested(1, 0)", m_gamma), official);
  }

  TEST_F(ConvertedPhotonVariablesTest, Nesting)
  {
    double official = eval("convertedPhotonInvariantMass(0, 1)", m_gamma);
    EXPECT_DOUBLE_EQ(eval("convertedPhotonInvariantMassNested(0:0, 0:1)", m_mother), official);

    EXPECT_FLOAT_EQ(eval("convertedPhotonInvariantMassNested(0:1, 1)", m_mother), expectedMass(m_eMinus, m_ePlus2));
    EXPECT_FLOAT_EQ(eval("convertedPhotonInvariantMassNested(1, 0:1)", m_mother), expectedMass(m_eMinus, m_ePlus2));
  }

  TEST_F(ConvertedPhotonVariablesTest, OutOfRange)
  {
    const Manager::Var* var = Manager::Instance().getVariable("convertedPhotonInvariantMassNested(0:5, 1)");
    ASSERT_NE(var, nullptr);
    double result = 0;
    EXPECT_B2WARNING(result = std::get<double>(var->function(m_mother)));
    EXPECT_TRUE(std::isnan(result));

    var = Manager::Instance().getVariable("convertedPhotonInvariantMassNested(0:0:0:3, 1:0:0)");
    ASSERT_NE(var, nullptr);
    EXPECT_B2WARNING(result = std::get<double>(var->function(m_mother)));
    EXPECT_TRUE(std::isnan(result));

    var = Manager::Instance().getVariable("convertedPhotonInvariantMassNested(0, 7)");
    ASSERT_NE(var, nullptr);
    EXPECT_B2WARNING(result = std::get<double>(var->function(m_gamma)));
    EXPECT_TRUE(std::isnan(result));
  }

  TEST_F(ConvertedPhotonVariablesTest, SameCharge)
  {
    EXPECT_TRUE(std::isnan(eval("convertedPhotonInvariantMassNested(0, 1)", m_sameSign)));
    EXPECT_TRUE(std::isnan(eval("convertedPhotonInvariantMassNested(0:0, 1)", m_mother)));
  }

  TEST_F(ConvertedPhotonVariablesTest, BadConfigDeathTest)
  {
    EXPECT_B2FATAL(Manager::Instance().getVariable("convertedPhotonInvariantMassNested(0)"));
    EXPECT_B2FATAL(Manager::Instance().getVariable("convertedPhotonInvariantMassNested(0, 1, 2)"));
  }

  TEST_F(ConvertedPhotonVariablesTest, InvalidIndex)
  {
    for (const std::string name : {
           "convertedPhotonInvariantMassNested(a:1, 1)", "convertedPhotonInvariantMassNested(0, -1)",
           "convertedPhotonInvariantMassNested(0::1, 1)"
         }) {
      const Manager::Var* var = Manager::Instance().getVariable(name);
      ASSERT_NE(var, nullptr);
      double result = 0;
      EXPECT_B2WARNING(result = std::get<double>(var->function(m_mother)));
      EXPECT_TRUE(std::isnan(result));
    }
  }
}
