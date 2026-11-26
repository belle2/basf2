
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

#ifndef EVTBTO3PICPB2_HH
#define EVTBTO3PICPB2_HH

#include "EvtGenBase/EvtDecayAmp.hh"
#include "EvtGenBase/EvtVector4R.hh"
#include "generators/evtgen/models/EvtBTo3hCPB2.h"

#include <complex>

class EvtParticle;

namespace Belle2 {

  /**
   * EvtGen model for B0 -> pi+ pi- pi0 with time-dependent CP violation
   * (Belle II modified version of EvtGen's BTO3PI_CP).
   *
   * Dec-file arguments (21): dm; the B0 amplitudes A+, A-, A0 and the B0bar
   * amplitudes Abar+, Abar-, Abar0 as (re, im) pairs, where the label is the
   * rho charge (e.g. Abar+ = B0bar -> rho+ pi-); the rho(1450) and rho(1700)
   * admixture coefficients beta and gamma; and the masses and widths of
   * rho(770), rho(1450) and rho(1700).
   */
  class EvtBTo3piCPB2 : public EvtDecayAmp {
  public:
    /** Default constructor. */
    EvtBTo3piCPB2() {}

    /** Returns the model name: BTO3PI_CPB2. */
    std::string getName() override ;
    /** Returns a new instance of the model. */
    EvtBTo3piCPB2* clone() override ;

    /** Checks the number of arguments and the daughter and parent spins. */
    void init() override;
    /** Scans the Dalitz plot to normalise the amplitude and sets the maximum probability. */
    void initProbMax() override;

    /** Generates the daughter momenta and the time-dependent amplitude for one decay. */
    void decay(EvtParticle* p) override;

  private:
    EvtBTo3hCPB2 m_generator; /**< Dalitz-plot kinematics and amplitude generator. */
    double m_probMax = 1.5; /**< Hit-and-miss maximum probability; decay() warns if |amp|^2 exceeds it. */
  };
}

#endif
