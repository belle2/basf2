/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#pragma once

#include <ftl/dataobjects/FTLDigit.h>

namespace Belle2 {

  namespace FTL {
    /**
     * Class to represent one pixel, used in clustering for fast access
     *
     * This class is a wrapper around FTLDigit or FTLRawHit to provide ordered
     * access. Ordering is row-wise: first all digits/rawhits belonging to the
     * first row, ordered by column in ascending order.
     *
     * The Pixel object contains a copy of the essential values of the FTLDigit
     * or FTLRawHit to speed up lookup during sorting or clustering. FTLDigit
     * or RawHit is not used directly as
     * a) we need the index of the digit after clustering and the digit
     * does not keep its own index and
     * b) Inheriting from TObject makes the FTLDigit more than three
     * times larger than this small class
     */
    class Pixel {
    public:
      /** Construct using only an index, used for testing. */
      explicit Pixel(unsigned int index = 0): m_index(index), m_u(0), m_v(0),
        m_charge(0), m_time(999.0) {}
      /** Construct from a given FTLDigit and its store index */
      Pixel(const FTLDigit* digit, unsigned int index): m_index(index),
        m_u(digit->getUCellID()), m_v(digit->getVCellID()),
        m_charge(digit->getCharge()), m_time(digit-> getTime()) {}


      /** Construct using an index, coordinates and charge. */
      Pixel(unsigned int index, unsigned short u, unsigned short v, float charge, float time):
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
      /** Return the time of the Pixel */
      float getTime() const { return m_time; }
      /** Return the Index of the digit */
      unsigned int getIndex() const { return m_index; }
      /** Adjust the charge of a pixel */
      void setCharge(float newCharge) { m_charge = newCharge; }
      /** adjust the time of a pixel */
      void setTime(float newTime) {m_time = newTime;}

    private:
      /** Index of the corresponding FTLDigit in the StoreArray */
      unsigned int m_index;
      /** Cell ID in u */
      unsigned short m_u;
      /** Cell ID in v */
      unsigned short m_v;
      /** Charge of the pixel */
      float m_charge;
      /** Time of the pixel */
      float m_time;
    };

  } // FTL namespace
} // Belle2 namespace
