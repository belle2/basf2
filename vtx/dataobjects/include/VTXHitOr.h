/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#pragma once
#ifndef VTX_DATAOBJECTS_VTXHITOR_H
#define VTX_DATAOBJECTS_VTXHITOR_H

#include <framework/dataobjects/DigitBase.h>
#include <vxd/dataobjects/VxdID.h>

namespace Belle2 {
  /**
   * VTX HitOr / PTD timing object.
   *
   * Represents the peripheral TDC (PTD) leading-edge timestamp for a
   * trigger group (e.g. 8 columns in OBELIX-1) on a VTX sensor, separate
   * from the spatial VTXDigit pixel hits.
   */
  class VTXHitOr : public DigitBase {
  public:
    /** Default constructor for ROOT. */
    VTXHitOr(): m_sensorID(0), m_triggerGroup(0), m_time(0) {}

    /** Constructor.
     * @param sensorID Sensor compact ID.
     * @param triggerGroup Trigger group (column / groupWidth) index on the sensor.
     * @param time PTD leading-edge time in ns (quantized, bin centre; 0 = none).
     */
    VTXHitOr(VxdID sensorID, unsigned short triggerGroup, float time):
      m_sensorID(sensorID), m_triggerGroup(triggerGroup), m_time(time) {}

    /** Get the sensor ID. */
    VxdID getSensorID() const { return m_sensorID; }

    /** Get the trigger group index on the sensor. */
    unsigned short getTriggerGroup() const { return m_triggerGroup; }

    /** Get PTD leading-edge time in ns (0 = none). */
    float getTime() const { return m_time; }

    /** Set PTD leading-edge time in ns. */
    void setTime(float time) { m_time = time; }

    /** Unique channel ID for BG overlay: (sensorID << 16) + triggerGroup. */
    unsigned int getUniqueChannelID() const override
    {
      return static_cast<unsigned int>(m_triggerGroup) + (static_cast<unsigned int>(m_sensorID) << 16);
    }

    /** BG pile-up: keep the earliest non-zero leading-edge timestamp. */
    DigitBase::EAppendStatus addBGDigit(const DigitBase* bg) override
    {
      const VTXHitOr* bgHitOr = dynamic_cast<const VTXHitOr*>(bg);
      if (bgHitOr) {
        float bgTime = bgHitOr->getTime();
        if (bgTime != 0 && (m_time == 0 || bgTime < m_time)) m_time = bgTime;
      }
      return DigitBase::c_DontAppend;
    }

  private:
    unsigned short m_sensorID;     /**< Compressed sensor identifier. */
    unsigned short m_triggerGroup; /**< Trigger group index in u (columns). */
    float m_time;                  /**< PTD leading-edge time in ns (quantized). */

    ClassDefOverride(VTXHitOr, 1)
  };
} // end namespace Belle2

#endif
