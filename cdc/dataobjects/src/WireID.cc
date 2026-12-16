/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include "cdc/dataobjects/WireID.h"
#include "cdc/geometry/CDCGeometryParConstants.h"

using namespace Belle2;
using namespace std;

void WireID::setWireID(const unsigned short iCLayer, const unsigned short iWire)
{
  B2DEBUG(250, "setWireID called with " << iCLayer << ", " << iWire);
  if (iCLayer < 8) {
    setWireID(0, iCLayer, iWire);
  } else {
    setWireID(((iCLayer - 8) / 6) + 1, (iCLayer - 2) % 6, iWire);
  }
}

unsigned short WireID::getICLayer() const
{
  if (getISuperLayer() == 0) { return getILayer(); }
  return 8 + (getISuperLayer() - 1) * 6 + getILayer();
}

unsigned short WireID::getIDenseWire() const
{
  const unsigned short iSuperLayer = getISuperLayer();
  if (iSuperLayer >= c_nSuperLayers
      or getILayer() >= c_nLayersPerSuperLayer[iSuperLayer]
      or getIWire() >= c_nWiresPerLayer[iSuperLayer]) {
    B2ERROR("WireID::getIDenseWire() called for an invalid wire ID."
            << LogVar("superlayer", iSuperLayer) << LogVar("layer", getILayer()) << LogVar("wire", getIWire()));
    return c_nSenseWires;
  }
  unsigned short iDenseWire = 0;
  for (unsigned short sl = 0; sl < iSuperLayer; ++sl) {
    iDenseWire += c_nLayersPerSuperLayer[sl] * c_nWiresPerLayer[sl];
  }
  return iDenseWire + getILayer() * c_nWiresPerLayer[iSuperLayer] + getIWire();
}

WireID::WireID(const unsigned short iCLayer, const unsigned short iWire)
{
  setWireID(iCLayer, iWire);
}

WireID::WireID(const unsigned short iSuperLayer, const unsigned short iLayer, const unsigned short iWire)
{
  setWireID(iSuperLayer, iLayer, iWire);
}
