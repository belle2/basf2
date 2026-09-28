/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#ifndef STL_SENSITIVEDETECTOR_H_
#define STL_SENSITIVEDETECTOR_H_

#include <stl/dataobjects/STLSimHit.h>
#include <stl/dataobjects/STLTrueHit.h>
#include <vxd/simulation/SensitiveDetector.h>

namespace Belle2 {
  /** Namespace to encapsulate code needed for simulation and reconstrucion of the STL */
  namespace STL {
    /** The STL Sensitive Detector class. */
    typedef VXD::SensitiveDetector<STLSimHit, STLTrueHit> SensitiveDetector;
  } //end of namespace STL
} // end of namespace Belle2

#endif /* STL_SENSITIVEDETECTOR_H_ */
