/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#pragma once

#include <pxd/dataobjects/PXDDigit.h>

namespace Belle2 {
  /**
   * The FTL digit class.
   *
   * This is a development implementation which is intentionally kept
   * somewhat bulky.
   */

  class FTLDigit : public PXDDigit {
  public:
    /** default constructor for ROOT */
    FTLDigit(): PXDDigit(), m_time(0.0f) {}

    /** Useful Constructor.
     * @param sensorID Sensor compact ID.
     * @param uCellID Cell ID in "r-phi".
     * @param vCellID Cell ID in "z".
     * @param charge The charge collected in the cell.
     * @param time The time of the collected hit.
     */
    FTLDigit(VxdID sensorID, unsigned short uCellID, unsigned short vCellID,
             unsigned short charge, float time = 0.0f): PXDDigit(sensorID, uCellID, vCellID, charge), m_time(time)
    {}

    /** Set time.
     * @param timming info .
     */
    void setTime(float time) { m_time = time; }

    /** Get timing info.
     * @return time info in the cell.
     */
    float getTime() const { return m_time; }

  private:
    /** time of the hit in ps */
    float m_time = 0.0f;

    ClassDef(FTLDigit, 1)
  };
} // end namespace Belle2
