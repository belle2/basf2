/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <cdc/dataobjects/WireID.h>
#include <cdc/geometry/CDCGeometryParConstants.h>
#include <framework/utilities/TestHelpers.h>

#include <gtest/gtest.h>

#include <vector>

using namespace Belle2;

namespace {

  /** Dense wire index of selected wires, including the first wire of a reduced CDC without SL0 and SL1. */
  TEST(WireIDTest, DenseWireFixedValues)
  {
    EXPECT_EQ(WireID(0, 0).getIDenseWire(), 0);
    EXPECT_EQ(WireID(0, 159).getIDenseWire(), 159);
    EXPECT_EQ(WireID(8, 0).getIDenseWire(), 1280);    // first wire of SL1
    EXPECT_EQ(WireID(14, 0).getIDenseWire(), 2240);   // first wire of SL2 (e.g. CDCReducedNoSL0SL1)
    EXPECT_EQ(WireID(55, 383).getIDenseWire(), c_nSenseWires - 1);
  }

  /** All wires of the full CDC map one-to-one onto 0 ... c_nSenseWires-1, in the order of the
   *  continuous layer and wire numbers and in agreement with the formula used before. */
  TEST(WireIDTest, DenseWireIsBijective)
  {
    unsigned short nLayerWires[c_nSuperLayers];
    nLayerWires[0] = 1280;
    for (unsigned sl = 1; sl < c_nSuperLayers; ++sl) {
      nLayerWires[sl] = nLayerWires[sl - 1] + 6 * (160 + (sl - 1) * 32);
    }

    std::vector<int> nUsed(c_nSenseWires, 0);
    unsigned short expected = 0;
    for (unsigned short iCLayer = 0; iCLayer < c_maxNSenseLayers; ++iCLayer) {
      const unsigned short nWires = c_nWiresPerLayer[WireID(iCLayer, 0).getISuperLayer()];
      for (unsigned short iWire = 0; iWire < nWires; ++iWire) {
        const WireID wireID(iCLayer, iWire);
        const unsigned short sl = wireID.getISuperLayer();
        const unsigned short layer = wireID.getILayer();
        const unsigned short previousFormula = (sl == 0) ? 160 * layer + iWire :
                                               nLayerWires[sl - 1] + (160 + 32 * (sl - 1)) * layer + iWire;
        const unsigned short iDenseWire = wireID.getIDenseWire();
        ASSERT_LT(iDenseWire, c_nSenseWires);
        EXPECT_EQ(iDenseWire, expected);
        EXPECT_EQ(iDenseWire, previousFormula);
        ++nUsed[iDenseWire];
        ++expected;
      }
    }
    EXPECT_EQ(expected, c_nSenseWires);
    for (unsigned short i = 0; i < c_nSenseWires; ++i) {
      EXPECT_EQ(nUsed[i], 1) << "dense wire index " << i;
    }
  }

  /** Invalid wire IDs must not read out of bounds but return an invalid index and issue a B2ERROR. */
  TEST(WireIDTest, DenseWireInvalid)
  {
    // default-constructed WireID: super layer 15
    EXPECT_B2ERROR(EXPECT_EQ(WireID().getIDenseWire(), c_nSenseWires));
    // layer out of range: SL1 has only 6 layers
    EXPECT_B2ERROR(EXPECT_EQ(WireID(1, 6, 0).getIDenseWire(), c_nSenseWires));
    // wire out of range: SL0 has only 160 wires per layer
    EXPECT_B2ERROR(EXPECT_EQ(WireID(0, 0, 160).getIDenseWire(), c_nSenseWires));
    // the last valid wire of each super layer gives no error
    for (unsigned short sl = 0; sl < c_nSuperLayers; ++sl) {
      EXPECT_NO_B2ERROR(WireID(sl, c_nLayersPerSuperLayer[sl] - 1, c_nWiresPerLayer[sl] - 1).getIDenseWire());
    }
  }

}  // namespace
