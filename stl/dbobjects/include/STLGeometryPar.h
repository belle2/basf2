/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/
#pragma once

#include <stl/dbobjects/STLSensorInfoPar.h>
#include <vxd/dbobjects/VXDGeometryPar.h>
#include <vxd/dbobjects/VXDPolyConePar.h>

#include <vxd/dbobjects/VXDRotationSolidPar.h>

namespace Belle2 {


  /**
  * The Class for VXD geometry
  */

  class STLGeometryPar: public VXDGeometryPar {
  public:
    //! Default constructor
    STLGeometryPar() {}

    /** get STL halfshell Rotation Solids */
    const std::vector<VXDRotationSolidPar>& getRotationSolids() const {return m_halfShell;}
    /** get STL halfshell Rotation Solids */
    std::vector<VXDRotationSolidPar>& getRotationSolids() {return m_halfShell;}

    /** build support */
    bool getBuildSupport() const { return (m_nCutouts > 0); }
    /** get number of cutouts */
    int getNCutOuts() const { return m_nCutouts; }
    /** set number of cutouts */
    void setNCutOuts(int nCutouts) { m_nCutouts = nCutouts; }
    /** get width of cutouts */
    double getCutOutWidth() const { return m_cutOutWidth; }
    /** set width of cutouts */
    void setCutOutWidth(double width) { m_cutOutWidth = width; }
    /** get height of cutouts */
    double getCutOutHeight() const { return m_cutOutHeight; }
    /** set height of cutouts */
    void setCutOutHeight(double height) { m_cutOutHeight = height; }
    /** get  shift of cutouts */
    double getCutOutShift() const { return m_cutOutShift; }
    /** set  shift of cutouts */
    void setCutOutShift(double shift) { m_cutOutShift = shift; }
    /** get rphi of cutouts */
    double getCutOutRPhi() const { return m_cutOutRphi; }
    /** set rphi of cutouts */
    void setCutOutRPhi(double rphi) { m_cutOutRphi = rphi; }
    /** get start phi of cutouts */
    double getCutOutStartPhi() const { return m_cutOutStartPhi; }
    /** set start phi of cutouts */
    void setCutOutStartPhi(double start)  { m_cutOutStartPhi = start; }
    /** get deltaphi of cutouts */
    double getCutOutDeltaPhi() const { return m_cutOutDeltaPhi; }
    /** set deltaphi of cutouts */
    void setCutOutDeltaPhi(double delta) { m_cutOutDeltaPhi = delta; }

    /** get number of tubes */
    int getNTubes() const { return m_nTubes; }
    /** set number of tubes */
    void setNTubes(int nTubes)  { m_nTubes = nTubes; }
    /** get tubes minZ*/
    double getTubesMinZ() const { return m_tubesMinZ; }
    /** set tubes minZ*/
    void setTubesMinZ(double minZ) { m_tubesMinZ = minZ; }
    /** get tubes maxZ*/
    double getTubesMaxZ() const { return m_tubesMaxZ; }
    /** set tubes maxZ*/
    void setTubesMaxZ(double maxZ)  { m_tubesMaxZ = maxZ; }
    /** get tubes minR*/
    double getTubesMinR() const { return m_tubesMinR; }
    /** set tubes minR*/
    void setTubesMinR(double minR) { m_tubesMinR = minR; }
    /** get tubes maxR*/
    double getTubesMaxR() const { return m_tubesMaxR; }
    /** set tubes maxR*/
    void setTubesMaxR(double maxR) { m_tubesMaxR = maxR; }
    /** get tubes tubes RPhi*/
    double getTubesRPhi() const { return m_tubesRPhi; }
    /** set tubes tubes RPhi*/
    void setTubesRPhi(double rphi) { m_tubesRPhi = rphi; }
    /** get tubes tubes StartPhi*/
    double getTubesStartPhi() const { return m_tubesStartPhi; }
    /** set tubes tubes StartPhi*/
    void setTubesStartPhi(double start) { m_tubesStartPhi = start; }
    /** get tubes tubes DeltaPhi*/
    double getTubesDeltaPhi() const { return m_tubesDeltaPhi; }
    /** set tubes tubes DeltaPhi*/
    void setTubesDeltaPhi(double delta) { m_tubesDeltaPhi = delta; }
    /** get tubes tubes material*/
    const std::string& getTubesMaterial() const { return m_tubesMaterial; }
    /** set tubes tubes material*/
    void setTubesMaterial(const std::string& material) { m_tubesMaterial = material; }
    /** get  Endflanges */
    const std::vector<VXDPolyConePar>& getEndflanges() const {return m_endflanges;}
    /** get  sensorInfos */
    std::vector<STLSensorInfoPar*>& getSensorInfos()  {return m_SensorInfo;}
    /** get  Endflanges */
    std::vector<VXDPolyConePar>& getEndflanges() {return m_endflanges;}

  private:

    /** Vector of pointers to SensorInfo objects */
    std::vector<STLSensorInfoPar*> m_SensorInfo;

    /** STL Endflanges */
    std::vector<VXDPolyConePar> m_endflanges;

    /** STL Half Shell parameters */
    std::vector<VXDRotationSolidPar> m_halfShell;

    /** Number of STL endflange coutOuts */
    int m_nCutouts {0};
    /** Width of STL endflange coutOuts */
    double m_cutOutWidth {0};
    /** Height of STL endflange coutOuts */
    double m_cutOutHeight {0};
    /** Shift of STL endflange coutOuts */
    double m_cutOutShift {0};
    /** Rphi of STL endflange coutOuts */
    double m_cutOutRphi {0};
    /** Start Rphi of STL endflange coutOuts */
    double m_cutOutStartPhi {0};
    /** Delta Rphi of STL endflange coutOuts */
    double m_cutOutDeltaPhi {0};

    /** Number of STL carbon tubes */
    int m_nTubes {0};
    /** MinZ of STL carbon tubes */
    double m_tubesMinZ {0};
    /** MaxZ of STL carbon tubes */
    double m_tubesMaxZ {0};
    /** MinR of STL carbon tubes */
    double m_tubesMinR {0};
    /** MaxZ of STL carbon tubes */
    double m_tubesMaxR {0};
    /** Rphi of STL carbon tubes */
    double m_tubesRPhi {0};
    /** Start Rphi of STL carbon tubes */
    double m_tubesStartPhi {0};
    /** Delta Phi of STL carbon tubes */
    double m_tubesDeltaPhi {0};
    /** Material of STL carbon tubes */
    std::string m_tubesMaterial {"Carbon"};

    ClassDef(STLGeometryPar, 1);  /**< ClassDef, must be the last term before the closing {}*/
  };
} // end of namespace Belle2

