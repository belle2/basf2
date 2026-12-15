/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <stl/geometry/SensorInfo.h>
#include <framework/gearbox/Unit.h>
#include <framework/gearbox/Const.h>
#include <framework/geometry/BFieldManager.h>
#include <vxd/geometry/GeoCache.h>

using namespace std;
using namespace Belle2;
using namespace Belle2::STL;


double SensorInfo::getElectronMobility(double E) const
{
  // Electron parameters: maximum velocity, critical intensity, beta factor
  static double vmElec = 1.53 * pow(m_temperature, -0.87) * 1.E9 * Unit::cm
                         / Unit::s;
  static double EcElec = 1.01 * pow(m_temperature, +1.55) * Unit::V
                         / Unit::cm;
  static double betaElec = 2.57 * pow(m_temperature, +0.66) * 1.E-2;

  return (vmElec / EcElec * 1.
          / (pow(1. + pow((fabs(E) / EcElec), betaElec), (1. / betaElec))));
}

const ROOT::Math::XYZVector SensorInfo::getBField(const ROOT::Math::XYZVector& point) const
{
  ROOT::Math::XYZVector pointGlobal = pointToGlobal(point, true);
  ROOT::Math::XYZVector bGlobal = BFieldManager::getField(pointGlobal);
  ROOT::Math::XYZVector bLocal = vectorToLocal(bGlobal, true);
  return bLocal;
}

const ROOT::Math::XYZVector SensorInfo::getDriftVelocity(const ROOT::Math::XYZVector& E,
                                                         const ROOT::Math::XYZVector& B) const
{
  // Set mobility parameters
  double mobility = -getElectronMobility(E.R());
  double mobilityH = m_hallFactor * mobility;
  // Calculate products
  ROOT::Math::XYZVector EcrossB = E.Cross(B);
  ROOT::Math::XYZVector BEdotB = E.Dot(B) * B;
  ROOT::Math::XYZVector v = mobility * E + mobility * mobilityH * EcrossB
                            + mobility * mobilityH * mobilityH * BEdotB;
  v *= 1.0 / (1.0 + mobilityH * mobilityH * B.Mag2());
  return v;
}

int SensorInfo::getPixelKind(const VxdID sensorID __attribute__((unused)), double v __attribute__((unused))) const
{
  // Parameter sensorID is currently unused because STL currently has only one sensor type
  // Parameter v is unused because pixel type is not v dependent currently
  return 0;
}

int SensorInfo::getPixelKindNew(const VxdID& sensorID __attribute__((unused)), int vID __attribute__((unused))) const
{
  // Parameter sensorID is currently unused because STL currently has only one sensor type
  // Parameter v is unused because pixel type is not vID (pixel row) dependent currently
  return 0;
}


const ROOT::Math::XYZVector SensorInfo::getLorentzShift(double u, double v) const
{
  ROOT::Math::XYZVector position(u, v, 0);
  ROOT::Math::XYZVector currentBField = getBField(position);

  // Two configurations: with default B field (B~1.5T) and B=0T
  double shift = fabs(currentBField.y()) > Unit::T ? getThickness() / 2.* getTanLorentzAngle() : 0;
  position.SetX(shift);
  position.SetY(0);
  return position;
}
