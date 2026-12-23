/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#pragma once

#include <ftl/dataobjects/FTLSimHit.h>
#include <ftl/dataobjects/FTLTrueHit.h>
#include <vxd/simulation/SensitiveDetector.h>

namespace Belle2 {
  /** Namespace to encapsulate code needed for simulation and reconstrucion of the FTL */
  namespace FTL {
    /** The FTL Sensitive Detector class. */
    typedef VXD::SensitiveDetector<FTLSimHit, FTLTrueHit> SensitiveDetector;
  } //end of namespace FTL
} // end of namespace Belle2

