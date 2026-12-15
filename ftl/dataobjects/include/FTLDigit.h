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

    /** Time of a digit without timing information (noise only) */
    static constexpr float c_noTime = 999.0f;

    /** True if the time is a real time and not the c_noTime marker */
    static bool isTimed(float time) { return time < c_noTime - 1.0f; }

    /**
     * Implementation of the base class function used by the BG overlay.
     * The BG digit is always appended: whether it piles up with a simulated digit on the same
     * pixel or is a separate hit depends on their time difference. The FTLDigitSorter, which
     * runs after the overlay, merges the digits it cannot resolve in time. This also avoids
     * the unique channel ID of the PXDDigit, which is not unique for more than 127 u cells.
     * @param bg BG digit
     * @return append status
     */
    DigitBase::EAppendStatus addBGDigit(const DigitBase* bg) override
    {
      (void)bg;
      return DigitBase::c_Append;
    }

  private:
    /** time of the hit in ns */
    float m_time = 0.0f;

    ClassDefOverride(FTLDigit, 1)
  };
} // end namespace Belle2
