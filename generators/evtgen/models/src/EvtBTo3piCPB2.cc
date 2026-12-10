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

// This is a modified version of EvtBTo3piCP.cpp: https://gitlab.cern.ch/evtgen/evtgen/-/blob/master/src/EvtGenModels/EvtBTo3piCP.cpp

#include <generators/evtgen/EvtGenModelRegister.h>
#include "EvtGenBase/EvtCPUtil.hh"
#include "EvtGenBase/EvtConst.hh"
#include "EvtGenBase/EvtId.hh"
#include "EvtGenBase/EvtPDL.hh"
#include "EvtGenBase/EvtParticle.hh"
#include "EvtGenBase/EvtReport.hh"
#include "generators/evtgen/models/EvtBTo3piCPB2.h"

#include <string>
#include <complex>
#include <fstream>
#include <iomanip>


#include <framework/datastore/StoreObjPtr.h>
#include <framework/dataobjects/EventMetaData.h>
#include <framework/logging/Logger.h>

namespace Belle2 {
  /** register the model in EvtGen */
  B2_EVTGEN_REGISTER_MODEL(EvtBTo3piCPB2);

  std::string EvtBTo3piCPB2::getName()
  {
    return "BTO3PI_CPB2";
  }

  EvtBTo3piCPB2* EvtBTo3piCPB2::clone()
  {
    return new EvtBTo3piCPB2;
  }

  void EvtBTo3piCPB2::init()
  {
    // Arguments: dm, 6 complex S amplitudes (= 12 reals), and 8 lineshape
    // parameters (beta, gamma, then mass/width for rho, rho(1450), rho(1700)).
    checkNArg(1 + 6 * 2 + 8);
    checkNDaug(3);

    checkSpinParent(EvtSpinType::SCALAR);

    checkSpinDaughter(0, EvtSpinType::SCALAR);
    checkSpinDaughter(1, EvtSpinType::SCALAR);
    checkSpinDaughter(2, EvtSpinType::SCALAR);
  }

  void EvtBTo3piCPB2::initProbMax()
  {
    // perform common blocks initialization before
    // first use
    //double alpha = getArg( 1 );

    EvtBTo3hCPpars pars;
    pars.S3_B0 = {getArg(1), getArg(2)};
    pars.S4_B0 = {getArg(3), getArg(4)};
    pars.S5_B0 = {getArg(5), getArg(6)};

    pars.S4_B0bar = {getArg(7), getArg(8)};   // Abar+ (B0bar -> rho+ pi-): S4_B0bar multiplies rho+ in compute3pi
    pars.S3_B0bar = {getArg(9), getArg(10)};  // Abar- (B0bar -> rho- pi+): S3_B0bar multiplies rho- in compute3pi
    pars.S5_B0bar = {getArg(11), getArg(12)};

    pars.beta_rho      = getArg(13);
    pars.gamma_rho     = getArg(14);
    pars.mass_rho      = getArg(15);
    pars.width_rho     = getArg(16);
    pars.mass_rho1450  = getArg(17);
    pars.width_rho1450 = getArg(18);
    pars.mass_rho1700  = getArg(19);
    pars.width_rho1700 = getArg(20);


    int iset;

    iset = 10000;

    EvtVector4R p4piplus, p4piminus, p4gamm1, p4gamm2;

    double realA, imgA, realbarA, imgbarA;

    m_generator.Evt3pi(pars, iset, p4piplus, p4piminus, p4gamm1, p4gamm2,
                       realA, imgA, realbarA, imgbarA);

    setProbMax(m_probMax);
  }

  void EvtBTo3piCPB2::decay(EvtParticle* p)
  {

    //added by Lange Jan4,2000
    static const EvtId B0 = EvtPDL::getId("B0");
    static const EvtId B0B = EvtPDL::getId("anti-B0");

    double t;
    EvtId other_b;

    // get time and flavor of the other B
    EvtCPUtil::getInstance()->OtherB(p, t, other_b, 0.5);


    EvtParticle* pip, *pim, *pi0;

    p->makeDaughters(getNDaug(), getDaugs());

    //  p->init_daug(SCALAR,&pip,SCALAR,&pim,SCALAR,&pi0);
    pip = p->getDaug(0);
    pim = p->getDaug(1);
    pi0 = p->getDaug(2);

    EvtVector4R p4[3];

    double dm = getArg(0);

    EvtBTo3hCPpars pars;
    pars.S3_B0 = {getArg(1), getArg(2)};
    pars.S4_B0 = {getArg(3), getArg(4)};
    pars.S5_B0 = {getArg(5), getArg(6)};

    pars.S4_B0bar = {getArg(7), getArg(8)};
    pars.S3_B0bar = {getArg(9), getArg(10)};
    pars.S5_B0bar = {getArg(11), getArg(12)};

    pars.beta_rho      = getArg(13);
    pars.gamma_rho     = getArg(14);
    pars.mass_rho      = getArg(15);
    pars.width_rho     = getArg(16);
    pars.mass_rho1450  = getArg(17);
    pars.width_rho1450 = getArg(18);
    pars.mass_rho1700  = getArg(19);
    pars.width_rho1700 = getArg(20);


    int iset;

    iset = 0;

    // pi+ pi- pi0(->gamma gamma)
    EvtVector4R p4piplus, p4piminus, p4gamm1, p4gamm2;

    double realA, imgA, realbarA, imgbarA;

    m_generator.Evt3pi(pars, iset, p4[0], p4[1], p4gamm1, p4gamm2, realA,
                       imgA, realbarA, imgbarA);

    // pi0 = gamma1 + gamma2
    p4[2] = p4gamm1 + p4gamm2;

    if (pip->getId() == EvtPDL::getId("pi+")) {
      pip->init(getDaug(0), p4[0]);
      pim->init(getDaug(1), p4[1]);
    } else {
      pip->init(getDaug(0), p4[1]);
      pim->init(getDaug(1), p4[0]);
    }

    pi0->init(getDaug(2), p4[2]);

    EvtComplex amp;

    EvtComplex A(realA, imgA);
    EvtComplex Abar(realbarA, imgbarA);


    if (other_b == B0B) {
      // A*cos(dm/2*t) + i*Abar*sin(dm/2*t)
      amp = A * cos(dm * t / (2 * EvtConst::c)) +
            EvtComplex(0., 1.) * Abar * sin(dm * t / (2 * EvtConst::c));
    }
    if (other_b == B0) {
      amp = Abar * cos(dm * t / (2 * EvtConst::c)) +
            EvtComplex(0., 1.) * A * sin(dm * t / (2 * EvtConst::c));
    }

    vertex(amp);

    // Events above probmax are accepted with probability 1 -> saturated Dalitz spectra.
    if (abs2(amp) > m_probMax) {
      B2WARNING("BTO3PI_CPB2: |amp|^2 = " << abs2(amp) << " > probmax = " << m_probMax
                << " -> Dalitz spectrum saturated, increase the probmax margin");
    }

    return;
  }

}
