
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

#ifndef EVTBTO3PICPB2_HH
#define EVTBTO3PICPB2_HH

#include "EvtGenBase/EvtDecayAmp.hh"
#include "EvtGenBase/EvtVector4R.hh"
#include "generators/evtgen/models/EvtBTo3hCPB2.h"

#include <complex>

class EvtParticle;

namespace Belle2 {

  class EvtBTo3piCPB2 : public EvtDecayAmp {
  public:
    EvtBTo3piCPB2() {}

    std::string getName() override ;
    EvtBTo3piCPB2* clone() override ;

    void init() override;
    void initProbMax() override;

    void decay(EvtParticle* p) override;

  private:
    EvtBTo3hCPB2 m_generator;
    double m_probMax = 1.5; // hit-and-miss maximum; decay() warns if |amp|^2 exceeds it
  };
}

#endif
