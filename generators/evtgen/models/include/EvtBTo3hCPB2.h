
/***********************************************************************
* Copyright 1998-2020 CERN for the benefit of the EvtGen authors       *
*                                                                      *
* This file is part of EvtGen.                                         *
*                                                                      *
* EvtGen is free software: you can redistribute it and/or modify       *
* it under the terms of the GNU General Public License as published by *
* the Free Software Foundation, either version 3 of the License, or    *
* (at your option) any later version.                                  *
*                                                                      *
* EvtGen is distributed in the hope that it will be useful,            *
* but WITHOUT ANY WARRANTY; without even the implied warranty of       *
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the        *
* GNU General Public License for more details.                         *
*                                                                      *
* You should have received a copy of the GNU General Public License    *
* along with EvtGen.  If not, see <https://www.gnu.org/licenses/>.     *
***********************************************************************/

/* Modified for Belle II,
 * Modified Breit-Wigner definition and particle properties moved as EvtGen parameters.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef EVTBTO3HCPB2_HH
#define EVTBTO3HCPB2_HH

#include "EvtGenBase/EvtDecayAmp.hh"
#include "EvtGenBase/EvtVector4R.hh"

#include <complex>

class EvtParticle;

/**
 * Parameters of the B0 -> pi+ pi- pi0 model, filled from the dec-file arguments.
 * S3/S4 are labelled by CP conjugation, not by rho charge: for B0 the S3 term
 * multiplies rho+, but for B0bar it multiplies rho- (see EvtBTo3hCPB2::compute3pi).
 */
struct EvtBTo3hCPpars {
  std::complex<double> S3_B0;    /**< B0 coefficient of rho+ (B0 -> rho+ pi-). */
  std::complex<double> S4_B0;    /**< B0 coefficient of rho- (B0 -> rho- pi+). */
  std::complex<double> S5_B0;    /**< B0 coefficient of rho0 (B0 -> rho0 pi0). */
  std::complex<double> S3_B0bar; /**< B0bar coefficient of rho- (B0bar -> rho- pi+, CP partner of S3_B0). */
  std::complex<double> S4_B0bar; /**< B0bar coefficient of rho+ (B0bar -> rho+ pi-, CP partner of S4_B0). */
  std::complex<double> S5_B0bar; /**< B0bar coefficient of rho0 (B0bar -> rho0 pi0). */

  double beta_rho;      /**< rho(1450) admixture coefficient in the rho lineshape (EvtCRhoF_W). */
  double gamma_rho;     /**< rho(1700) admixture coefficient in the rho lineshape (EvtCRhoF_W). */
  double mass_rho;      /**< rho(770) mass [GeV], shared by rho+, rho- and rho0. */
  double width_rho;     /**< rho(770) width [GeV], shared by rho+, rho- and rho0. */
  double mass_rho1450;  /**< rho(1450) mass [GeV]. */
  double width_rho1450; /**< rho(1450) width [GeV]. */
  double mass_rho1700;  /**< rho(1700) mass [GeV]. */
  double width_rho1700; /**< rho(1700) width [GeV]. */
};


/**
 * Dalitz-plot generator and amplitude calculator for B0 -> pi+ pi- pi0, used by
 * EvtBTo3piCPB2 (Belle II modified version of EvtGen's EvtBTo3hCP).
 * Each rho amplitude is -4 p* q* cos(theta) times a Gounaris-Sakurai
 * rho(770) + rho(1450) + rho(1700) lineshape, with a cyclic helicity convention.
 */
class EvtBTo3hCPB2 {
public:
  /**
   * Generates a pi+ pi- pi0 (pi0 -> gamma gamma) event and returns the B0 and B0bar amplitudes.
   * iset = 0: generate one event; iset > 0: scan iset Dalitz points to set the amplitude
   * normalisation (used in initProbMax); iset < 0: evaluate the amplitudes for the given momenta.
   * The first momentum argument is the pi+ (the name is inherited from the K pi pi mode).
   */
  void Evt3pi(const EvtBTo3hCPpars& pars, int iset, EvtVector4R& p_K_plus,
              EvtVector4R& p_pi_minus, EvtVector4R& p_gamma_1,
              EvtVector4R& p_gamma_2, double& Real_B0, double& Imag_B0,
              double& Real_B0bar, double& Imag_B0bar);

private:
  /** Copies the amplitudes and lineshape parameters from pars into the members and sets m_MB2. */
  void setConstants(const EvtBTo3hCPpars& pars);
  /**
   * Computes the B0 and B0bar amplitudes for pi+ (p1), pi0 (p2) and pi- (p3) momenta in the
   * B rest frame, divided by the pole-compensation weight for iset >= 0. Returns an error flag.
   */
  int compute3pi(EvtVector4R& p1, EvtVector4R& p2, EvtVector4R& p3,
                 double& real_B0, double& imag_B0, double& real_B0bar,
                 double& imag_B0bar, int set);

  /**
   * Generates the three daughter momenta in the B rest frame.
   * Modes: 0 = K pi pi, 1 = 3pi, 2 = MPP, 3 = P00; only mode 1 is implemented.
   */
  void firstStep(EvtVector4R& p1, EvtVector4R& p2, EvtVector4R& p3, int mode);
  /**
   * Generates the squared invariant masses m12, m13 and m23, with one randomly chosen pair
   * drawn from a Breit-Wigner around the rho(770) (pole compensation).
   */
  void generateSqMasses_3pi(double& m12, double& m13, double& m23, double MB2,
                            double m1sq, double m2sq, double m3sq);

  /** Applies a random 3D rotation to p; a new rotation is drawn if newRot is non-zero, otherwise the last one is reused. */
  void rotation(EvtVector4R& p, int newRot);
  /** Decays the pi0 with momentum p isotropically into two photons pgamma1 and pgamma2. */
  void gammaGamma(EvtVector4R& p, EvtVector4R& pgamma1, EvtVector4R& pgamma2);
  /**
   * Returns the amplitude of a resonance in the (p1, p2) pair with bachelor p3:
   * -4 p* q* cos(theta) times EvtCRhoF_W for the rho (Mass = 0), or cos(theta) times
   * a relativistic Breit-Wigner with the given Mass and Width otherwise.
   */
  EvtComplex BreitWigner(EvtVector4R& p1, EvtVector4R& p2, EvtVector4R& p3,
                         int& ierr, double Mass = 0, double Width = 0);
  /** Relativistic P-wave Breit-Wigner at s = m^2, with pole mass squared Am2, width Gam and threshold Am2Min. */
  EvtComplex EvtRBW(double s, double Am2, double Gam, double Am2Min);
  /** rho lineshape (rho(770) + beta rho(1450) + gamma rho(1700)) / (1 + beta + gamma), Gounaris-Sakurai by default. */
  EvtComplex EvtCRhoF_W(double s);
  /** Kuhn-Santamaria (relativistic) Breit-Wigner for a pi pi resonance. */
  EvtComplex EvtcBW_KS(double s, double Am2, double Gam);
  /** Gounaris-Sakurai Breit-Wigner for a pi pi resonance, normalised to 1 at s = 0. */
  EvtComplex EvtcBW_GS(double s, double Am2, double Gam);
  /** Gounaris-Sakurai constant d(m^2). */
  double d(double AmRho2);
  /** Pion momentum in the pi pi rest frame, k(s) = sqrt(s - 4 m_pi^2) / 2. */
  double k(double s);
  /** Gounaris-Sakurai function f(s). */
  double Evtfs(double s, double AmRho2, double GamRho);
  /** Gounaris-Sakurai function h(s). */
  double h(double s);
  /** Derivative dh/ds of the Gounaris-Sakurai function h(s). */
  double dh_ds(double s);

  EvtComplex m_Mat_S3; /**< B0 coefficient of rho+. */
  EvtComplex m_Mat_S4; /**< B0 coefficient of rho-. */
  EvtComplex m_Mat_S5; /**< Twice the B0 coefficient of rho0 (compute3pi multiplies by 0.5). */
  EvtComplex m_Nat_S3; /**< B0bar coefficient of rho-. */
  EvtComplex m_Nat_S4; /**< B0bar coefficient of rho+. */
  EvtComplex m_Nat_S5; /**< Twice the B0bar coefficient of rho0 (compute3pi multiplies by 0.5). */
  double m_MB2 =
    27.929242450; /**< m_B^2 + m_pi+^2 + m_pi-^2 + m_pi0^2, the sum of the three Dalitz invariants [GeV^2] (calculated from other masses in the code) */
  double m_pi = M_PI; /**< pi. */
  // rho lineshape parameters; defaults match the previous hardcoded
  // Gounaris-Sakurai values and are overridden by the dec file (see
  // setConstants(const EvtBTo3hCPpars&)).
  double m_Mass_rho =
    0.7757;     /**< rho(770) mass [GeV], shared by rho+, rho- and rho0 (value taken from the decay file, the default value is given here) */
  double m_Gam_rho =
    0.1508;      /**< rho(770) width [GeV], shared by rho+, rho- and rho0 (value taken from the decay file, the default value is given here) */
  double m_Mass_rhoP = 1.448;     /**< rho(1450) mass [GeV] (value taken from the decay file, the default value is given here) */
  double m_Gam_rhoP = 0.503;      /**< rho(1450) width [GeV] (value taken from the decay file, the default value is given here) */
  double m_Mass_rhoPP = 1.757;    /**< rho(1700) mass [GeV] (value taken from the decay file, the default value is given here) */
  double m_Gam_rhoPP = 0.237;     /**< rho(1700) width [GeV] (value taken from the decay file, the default value is given here) */
  double m_beta_rho =
    -0.161;     /**< rho(1450) admixture coefficient in EvtCRhoF_W (value taken from the decay file, the default value is given here) */
  double m_gamma_rho =
    0.076;     /**< rho(1700) admixture coefficient in EvtCRhoF_W (value taken from the decay file, the default value is given here) */
  double m_M_B = 5.2794;          /**< B0 mass [GeV] (set from EvtPDL in Evt3pi). */
  double m_M_pip = 0.13957;       /**< pi+ mass [GeV] (set from EvtPDL in Evt3pi). */
  double m_M_pim = 0.13957;       /**< pi- mass [GeV] (set from EvtPDL in Evt3pi). */
  double m_M_pi0 = 0.134976;      /**< pi0 mass [GeV] (set from EvtPDL in Evt3pi). */

  double m_rotMatrix[3][3]; /**< Current random rotation matrix (see rotation()). */
  double m_factor_max = 1; /**< Amplitude normalisation from the initProbMax scan, 1/sqrt(4 F_max). */
};

#endif

