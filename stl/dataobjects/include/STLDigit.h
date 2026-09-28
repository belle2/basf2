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
   * The STL digit class.
   *
   * This is a development implementation which is intentionally kept
   * somewhat bulky.
   */

  class STLDigit : public PXDDigit {
  public:
    /** default constructor for ROOT */
    STLDigit(): PXDDigit() {}

    /** Useful Constructor.
     * @param sensorID Sensor compact ID.
     * @param uCellID Cell ID in "r-phi".
     * @param vCellID Cell ID in "z".
     * @param charge The charge collected in the cell.
     */
    STLDigit(VxdID sensorID, unsigned short uCellID, unsigned short vCellID,
             unsigned short charge): PXDDigit(sensorID, uCellID, vCellID, charge)
    {}

    /**
     * Implementation of base class function used by the BG overlay.
     * The unique channel ID inherited from PXDDigit is not unique for the large
     * STL sensors (u cell IDs overlap with the sensor bits), so it is only used as
     * a lookup key: the BG digit is merged only if it is really on the same pixel.
     * @param bg BG digit
     * @return append status
     */
    DigitBase::EAppendStatus addBGDigit(const DigitBase* bg) override
    {
      const auto* bgDigit = dynamic_cast<const STLDigit*>(bg);
      const bool samePixel = bgDigit->getSensorID() == getSensorID() and bgDigit->getUCellID() == getUCellID()
                             and bgDigit->getVCellID() == getVCellID();
      if (not samePixel) return DigitBase::c_Append;
      return PXDDigit::addBGDigit(bg);
    }

  private:
    ClassDef(STLDigit, 1)
  };
} // end namespace Belle2