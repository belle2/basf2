/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#pragma once
#ifndef VTX_DATAOBJECTS_VTXDIGIT_H
#define VTX_DATAOBJECTS_VTXDIGIT_H

#include <pxd/dataobjects/PXDDigit.h>

namespace Belle2 {
  /**
   * The VTX digit class.
   *
   * This is a development implementation which is intentionally kept
   * somewhat bulky.
   */

  class VTXDigit : public PXDDigit {
  public:
    /** default constructor for ROOT */
    VTXDigit(): PXDDigit(), m_time(0) {}

    /** Useful Constructor.
     * @param sensorID Sensor compact ID.
     * @param uCellID Cell ID in "r-phi".
     * @param vCellID Cell ID in "z".
     * @param charge The charge collected in the cell.
     * @param time TDC leading-edge time in ns, quantized to the TDC bin
     *             width of the digitizer (bin centre, bin 0 at t=0;
     *             0 = no timestamp, e.g. noise digits). Includes drift
     *             time and time-walk; not yet walk-corrected.
     */
    VTXDigit(VxdID sensorID, unsigned short uCellID, unsigned short vCellID,
             unsigned short charge, float time = 0): PXDDigit(sensorID, uCellID, vCellID, charge),
      m_time(time)
    {}

    /** Get TDC leading-edge time in ns (see constructor). */
    float getTime() const { return m_time; }
    /** Set TDC leading-edge time in ns. */
    void setTime(float time) { m_time = time; }

    /** BG pile-up: merge charge (base class), keep earliest timestamp,
     * since a TDC triggers on the first threshold crossing. */
    DigitBase::EAppendStatus addBGDigit(const DigitBase* bg) override
    {
      const VTXDigit* bgDigit = dynamic_cast<const VTXDigit*>(bg);
      float bgTime = bgDigit ? bgDigit->getTime() : 0;
      DigitBase::EAppendStatus status = PXDDigit::addBGDigit(bg);
      if (bgTime != 0 && (m_time == 0 || bgTime < m_time)) m_time = bgTime;
      return status;
    }

  private:
    float m_time; /**< TDC leading-edge time in ns (quantized). */
    ClassDef(VTXDigit, 6)
  };
} // end namespace Belle2

#endif