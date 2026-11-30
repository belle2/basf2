/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#ifndef VTX_PIXEL_H
#define VTX_PIXEL_H

#include <pxd/dataobjects/PXDRawHit.h>
#include <vtx/dataobjects/VTXDigit.h>

namespace Belle2 {

  namespace VTX {
    /**
     * Class to represent one pixel, used in clustering for fast access
     *
     * This class is a wrapper around VTXDigit or VTXRawHit to provide ordered
     * access. Ordering is row-wise: first all digits/rawhits belonging to the
     * first row, ordered by column in ascending order.
     *
     * The Pixel object contains a copy of the essential values of the VTXDigit
     * or VTXRawHit to speed up lookup during sorting or clustering. VTXDigit
     * or RawHit is not used directly as
     * a) we need the index of the digit after clustering and the digit
     * does not keep its own index and
     * b) Inheriting from TObject makes the VTXDigit/PXDRawHit more than three
     * times larger than this small class
     */
    class Pixel {
    public:
      /** Construct using only an index, used for testing. */
      explicit Pixel(unsigned int index = 0): m_index(index), m_u(0), m_v(0),
        m_charge(0), m_time(0) {}
      /** Construct from a given VTXDigit and its store index */
      Pixel(const VTXDigit* digit, unsigned int index): m_index(index),
        m_u(digit->getUCellID()), m_v(digit->getVCellID()),
        m_charge(digit->getCharge()), m_time(digit->getTime()) {}
      /** Construct from a given PXDRawHit and its store index */
      Pixel(const PXDRawHit* rawhit, unsigned int index): m_index(index),
        m_u(rawhit->getColumn()), m_v(rawhit->getRow()),
        m_charge(rawhit->getCharge()), m_time(0) {}

      /** Construct using an index, coordinates and charge. */
      Pixel(unsigned int index, unsigned short u, unsigned short v, float charge, float time = 0):
        m_index(index), m_u(u), m_v(v), m_charge(charge), m_time(time) {}

      /** Comparison operator, sorting by row,column in ascending order */
      bool operator<(const Pixel& b) const { return m_v < b.m_v || (m_v == b.m_v && m_u < b.m_u); }
      /** Comparison operator, sorting by row,column in ascending order */
      bool operator<=(const Pixel& b) const { return  m_v < b.m_v || (m_v == b.m_v && m_u <= b.m_u); }
      /** Comparison operator, sorting by row,column in ascending order */
      bool operator>(const Pixel& b) const { return b < *this; }
      /** Comparison operator, sorting by row,column in ascending order */
      bool operator>=(const Pixel& b) const { return  b <= *this; }
      /** Equality operator */
      bool operator==(const Pixel& b) const { return m_v == b.m_v && m_u == b.m_u; }

      /** Return the CellID in u */
      unsigned short getU() const { return m_u; }
      /** Return the CellID in v */
      unsigned short getV() const { return m_v; }
      /** Return the Charge of the Pixel */
      float getCharge() const { return m_charge; }
      /** Return the TDC time of the Pixel in ns (0 = none) */
      float getTime() const { return m_time; }
      /** Return the Index of the digit */
      unsigned int getIndex() const { return m_index; }
      /** Adjust the charge of a pixel */
      void setCharge(float newCharge) { m_charge = newCharge; }

    private:
      /** Index of the corresponding VTXDigit in the StoreArray */
      unsigned int m_index;
      /** Cell ID in u */
      unsigned short m_u;
      /** Cell ID in v */
      unsigned short m_v;
      /** Charge of the pixel */
      float m_charge;
      /** TDC leading-edge time of the pixel in ns */
      float m_time;
    };

  } // VTX namespace
} // Belle2 namespace

#endif //VTX_PIXEL_H
