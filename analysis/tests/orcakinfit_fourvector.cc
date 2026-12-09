/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <analysis/OrcaKinFit/FourVector.h>

#include <gtest/gtest.h>

using namespace Belle2::OrcaKinFit;

namespace {

  /** Test the relativistic quantities of the OrcaKinFit FourVector */
  TEST(OrcaKinFitFourVectorTest, BetaGamma)
  {
    // mass 2, momentum (3, 4, 12), energy sqrt(4 + 169)
    const ThreeVector p(3, 4, 12);
    const FourVector v(p, 2);

    EXPECT_NEAR(v.getM(), 2, 1e-12);
    EXPECT_NEAR(v.getGamma(), v.getE() / 2, 1e-12);

    const ThreeVector beta = v.getBeta();
    EXPECT_NEAR(beta.getX(), 3 / v.getE(), 1e-12);
    EXPECT_NEAR(beta.getZ(), 12 / v.getE(), 1e-12);

    // beta * gamma = p / m
    const ThreeVector betaGamma = v.getBetaGamma();
    EXPECT_NEAR(betaGamma.getX(), 1.5, 1e-12);
    EXPECT_NEAR(betaGamma.getY(), 2, 1e-12);
    EXPECT_NEAR(betaGamma.getZ(), 6, 1e-12);
  }

}
