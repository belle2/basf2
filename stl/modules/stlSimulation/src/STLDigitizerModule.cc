/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <stl/modules/stlSimulation/STLDigitizerModule.h>
#include <vxd/geometry/GeoCache.h>
#include <vxd/geometry/GeoTools.h>
#include <stl/geometry/SensorInfo.h>

#include <framework/logging/Logger.h>
#include <framework/gearbox/Unit.h>
#include <framework/gearbox/Const.h>
#include <framework/datastore/DataStore.h>
#include <framework/datastore/StoreArray.h>
#include <framework/datastore/RelationArray.h>
#include <framework/datastore/RelationIndex.h>

#include <mdst/dataobjects/MCParticle.h>
#include <stl/dataobjects/STLTrueHit.h>
#include <stl/dataobjects/STLDigit.h>
#include <cmath>

#include <TRandom.h>
#include <TMath.h>

using namespace std;
using namespace Belle2;
using namespace Belle2::STL;

//-----------------------------------------------------------------
//                 Register the Module
//-----------------------------------------------------------------
REG_MODULE(STLDigitizer);

//-----------------------------------------------------------------
//                 Implementation
//-----------------------------------------------------------------

STLDigitizerModule::STLDigitizerModule() :
  Module()
{
  setDescription("Digitize STLSimHits");
  setPropertyFlags(c_ParallelProcessingCertified);

  addParam("MCParticles", m_storeMCParticlesName, "MCParticle collection name", string(""));
  addParam("Digits", m_storeDigitsName, "Digits collection name", string(""));
  addParam("SimHits", m_storeSimHitsName, "SimHit collection name", string(""));
  addParam("TrueHits", m_storeTrueHitsName, "TrueHit collection name", string(""));
  addParam("UseToTCalibration", m_useTotCalibration, "Apply ToT calibration", false);
  addParam("ToT2DAC", m_tot2Dac, "ToT to DAC conversion factor", float(10.1));
  addParam("ToTCoefficientA", m_totCalibrationA, "ToT calibration coefficient A in ToT = A*Q + B - C/(Q-T) ", float(0.118));
  addParam("ToTCoefficientB", m_totCalibrationB, "ToT calibration coefficient B in: ToT = A*Q + B - C/(Q-T) ", float(1.3));
  addParam("ToTCoefficientC", m_totCalibrationC, "ToT calibration coefficient C in ToT = A*Q + B - C/(Q-T) ", float(1.4e2));
  addParam("ToTCoefficientT", m_totCalibrationT, "ToT calibration coefficient T in ToT = A*Q + B - C/(Q-T) ", float(4e1));
  addParam("ChargeCollectionEfficiency", m_cce, "Fraction CE of deposited charge that is collected", float(1.0));

  m_currentSensor = nullptr;
}

void STLDigitizerModule::initialize()
{
  //Register output collections:

  StoreArray<STLDigit> storeDigits(m_storeDigitsName);
  storeDigits.registerInDataStore();

  StoreArray<MCParticle> storeParticles(m_storeMCParticlesName);
  storeDigits.registerRelationTo(storeParticles);

  StoreArray<STLTrueHit> storeTrueHits(m_storeTrueHitsName);
  storeDigits.registerRelationTo(storeTrueHits);

  //Set default names for the relations
  m_relMCParticleSimHitName = DataStore::relationName(
                                DataStore::arrayName<MCParticle>(m_storeMCParticlesName),
                                DataStore::arrayName<STLSimHit>(m_storeSimHitsName));
  m_relTrueHitSimHitName = DataStore::relationName(
                             DataStore::arrayName<STLTrueHit>(m_storeTrueHitsName),
                             DataStore::arrayName<STLSimHit>(m_storeSimHitsName));
  m_relDigitMCParticleName = DataStore::relationName(
                               DataStore::arrayName<STLDigit>(m_storeDigitsName),
                               DataStore::arrayName<MCParticle>(m_storeMCParticlesName));
  m_relDigitTrueHitName = DataStore::relationName(
                            DataStore::arrayName<STLDigit>(m_storeDigitsName),
                            DataStore::arrayName<STLTrueHit>(m_storeTrueHitsName));

  B2DEBUG(20, "STLDigitizer Parameters (in system units, *=calculated +=set in xml):");
  B2DEBUG(20,
          " -->  MCParticles:        " << DataStore::arrayName<MCParticle>(m_storeMCParticlesName));
  B2DEBUG(20,
          " -->  SimHits:            " << DataStore::arrayName<STLSimHit>(m_storeSimHitsName));
  B2DEBUG(20,
          " -->  Digits:             " << DataStore::arrayName<STLDigit>(m_storeDigitsName));
  B2DEBUG(20,
          " -->  TrueHits:           " << DataStore::arrayName<STLTrueHit>(m_storeTrueHitsName));
  B2DEBUG(20, " -->  MCSimHitRel:        " << m_relMCParticleSimHitName);
  B2DEBUG(20, " -->  DigitMCRel:         " << m_relDigitMCParticleName);
  B2DEBUG(20, " -->  TrueSimRel:         " << m_relTrueHitSimHitName);
  B2DEBUG(20, " -->  DigitTrueRel:       " << m_relDigitTrueHitName);
}

void STLDigitizerModule::beginRun()
{
  //Fill map with all possible sensors This is too slow to be done every event so
  //we fill it once and only clear the content of the sensors per event, not
  //the whole map.
  // NOTE: Some VXDIDs will be added to the map on the way if we have multiple
  // frames, but they will stay and will be cleared appropriately, so this is not
  // a problem, and after a few events the performance will stabilize.
  m_sensors.clear();
  VXD::GeoCache& geo = VXD::GeoCache::getInstance();
  for (VxdID layer : geo.getLayers(SensorInfo::STL)) {
    for (VxdID ladder : geo.getLadders(layer)) {
      for (VxdID sensor : geo.getSensors(ladder)) {
        m_sensors[sensor] = Sensor();
      }
    }
  }
}


void STLDigitizerModule::event()
{
  for (Sensors::value_type& sensor : m_sensors) {
    sensor.second.clear();
  }
  m_currentSensor = 0;
  m_currentSensorInfo = 0;
  setReturnValue(0);

  StoreArray<MCParticle> storeMCParticles(m_storeMCParticlesName);

  StoreArray<STLSimHit> storeSimHits(m_storeSimHitsName); // inherits VXDSimHit

  StoreArray<STLTrueHit> storeTrueHits(m_storeTrueHitsName);

  RelationArray mcParticlesToSimHits(storeMCParticles, storeSimHits,
                                     m_relMCParticleSimHitName);
  RelationArray mcParticlesToTrueHits(storeMCParticles, storeTrueHits); // not used here
  RelationArray trueHitsToSimHits(storeTrueHits, storeSimHits,
                                  m_relTrueHitSimHitName);

  StoreArray<STLDigit> storeDigits(m_storeDigitsName);
  storeDigits.clear();

  RelationArray relDigitMCParticle(storeDigits, storeMCParticles,
                                   m_relDigitMCParticleName);
  relDigitMCParticle.clear();

  RelationArray relDigitTrueHit(storeDigits, storeTrueHits,
                                m_relDigitTrueHitName);
  relDigitTrueHit.clear();

  unsigned int nSimHits = storeSimHits.getEntries(); // from Geant
  if (nSimHits == 0)
    return;

  RelationIndex<MCParticle, STLSimHit> relMCParticleSimHit(storeMCParticles,
                                                           storeSimHits, m_relMCParticleSimHitName);
  RelationIndex<STLTrueHit, STLSimHit> relTrueHitSimHit(storeTrueHits,
                                                        storeSimHits, m_relTrueHitSimHitName);

  //Check sensor info and set pointers to current sensor

  for (unsigned int i = 0; i < nSimHits; ++i) {   // from Geant

    m_currentHit = storeSimHits[i];

    if (!m_currentHit->getElectrons()) continue;

    const RelationIndex<MCParticle, STLSimHit>::Element* mcRel =
      relMCParticleSimHit.getFirstElementTo(m_currentHit);

    if (mcRel) {

      m_currentParticle = mcRel->indexFrom;

      if (mcRel->weight < 0) {
        //This simhit is from a particle which was not saved by the simulation
        //so we do not take it into account for relations. Otherwise we might
        //end up adding positive and negative weights together
        m_currentParticle = -1;
      }
    } else {
      // Don't warn if this is a background SimHit
      if (m_currentHit->getBackgroundTag() == BackgroundMetaData::bg_none)
        B2WARNING(
          "Could not find MCParticle which produced STLSimhit " << i);
      m_currentParticle = -1;
    } // mcRel

    const RelationIndex<STLTrueHit, STLSimHit>::Element* trueRel =
      relTrueHitSimHit.getFirstElementTo(m_currentHit);

    //We only care about true hits from particles which have not been ignored

    if (trueRel && trueRel->weight > 0) {
      m_currentTrueHit = trueRel->indexFrom;
    } else {
      m_currentTrueHit = -1;
    }

    VxdID sensorID = m_currentHit->getSensorID();

    if (!m_currentSensorInfo || sensorID != m_currentSensorInfo->getID()) {

      m_currentSensorInfo =
        dynamic_cast<const SensorInfo*>(&VXD::GeoCache::getInstance().getSensorInfo(
                                          sensorID));
      if (!m_currentSensorInfo)
        B2FATAL("SensorInformation for Sensor " << sensorID
                << " not found, make sure that the geometry is set up correctly");

      m_currentSensor = &m_sensors[sensorID];

      B2DEBUG(20, "Sensor Parameters for Sensor " << sensorID << ": " << endl
              << " --> Width:        " << m_currentSensorInfo->getWidth() << endl
              << " --> Length:       " << m_currentSensorInfo->getLength() << endl
              << " --> uPitch:       " << m_currentSensorInfo->getUPitch() << endl
              << " --> vPitch        " << m_currentSensorInfo->getVPitch(-m_currentSensorInfo->getLength() / 2.0)
              << ", " << m_currentSensorInfo->getVPitch(m_currentSensorInfo->getLength() / 2.0) << endl
              << " --> Thickness:    " << m_currentSensorInfo->getThickness() << endl
              << " --> Vdepletion:   " << m_currentSensorInfo->getVdepletion() << endl
              << " --> BackVoltage:  " << m_currentSensorInfo->getBackVoltage() << endl
              << " --> ApplyElectronicEffects: " << (m_currentSensorInfo->getApplyElectronicEffects() ? "true" : "false") << endl
              << " --> ElectronicNoise:        " << m_currentSensorInfo->getElectronicNoise() << endl
              << " --> ApplyBinaryReadout:     " << (m_currentSensorInfo->getApplyBinaryReadout() ? "true" : "false") << endl
              << " --> BinaryHitThreshold:     " << m_currentSensorInfo->getBinaryHitThreshold()  << endl
              << " --> ElectronToADU:          " << m_currentSensorInfo->getElectronToADU() << endl
              << " --> MaxADUCode:             " << m_currentSensorInfo->getMaxADUCode()  << endl
              << " --> ApplyPoissonSmearing:   " << (m_currentSensorInfo->getApplyPoissonSmearing() ? "true" : "false") << endl
              << " --> ApplyIntegrationWindow: " << (m_currentSensorInfo->getApplyIntegrationWindow() ? "true" : "false") << endl
              << " --> SegmentLength:          " << m_currentSensorInfo->getSegmentLength() << endl
              << " --> ElectronGroupSize:      " << m_currentSensorInfo->getElectronGroupSize() << endl
              << " --> ElectronStepTime:       " << m_currentSensorInfo->getElectronStepTime()  << endl
              << " --> ElectronMaxSteps:       " << m_currentSensorInfo->getElectronMaxSteps()  << endl
              << " --> HardwareDelay:          " << m_currentSensorInfo->getHardwareDelay() << endl
              << " --> ADCunit:                " << m_currentSensorInfo->getADCunit() << endl
              << " --> CloudSize:              " << m_currentSensorInfo->getCloudSize() << endl
              << " --> Gq:                     " << m_currentSensorInfo->getGq() << endl
              << " --> X0average:              " << m_currentSensorInfo->getX0average() << endl
              << " --> TanLorentzAngle:        " << m_currentSensorInfo->getTanLorentzAngle() << endl
              << " --> Integration time:       " << m_currentSensorInfo->getIntegrationEnd() - m_currentSensorInfo->getIntegrationStart() <<
              endl);

    } // update sensorInfo

    B2DEBUG(10,
            "Processing hit " << i << " in Sensor " << sensorID << ", related to MCParticle " << m_currentParticle);

    processHit(); // currentHit = simHit

  } // simHits

  addNoiseDigits();
  saveDigits();
  //Return number of created digits:
  setReturnValue(storeDigits.getEntries());
}


void STLDigitizerModule::processHit() // simHit from Geant
{
  const SensorInfo& info = *m_currentSensorInfo;

  if (info.getApplyIntegrationWindow()) {
    //Ignore a hit which is outside of the active time
    float currentHitTime = m_currentHit->getGlobalTime();
    double m_stlIntegrationTime = info.getIntegrationEnd() - info.getIntegrationStart();
    if (currentHitTime <  -0.5 * m_stlIntegrationTime ||
        currentHitTime > 0.5 * m_stlIntegrationTime)
      return;
  }

  //Get step length and direction

  const ROOT::Math::XYZVector startPoint = m_currentHit->getPosIn();
  ROOT::Math::XYZVector stopPoint = m_currentHit->getPosOut();

  double dx = stopPoint.x() - startPoint.x();
  double dy = stopPoint.y() - startPoint.y();
  double dz = stopPoint.z() - startPoint.z();
  double trackLength2 = dx * dx + dy * dy + dz * dz;

  // Set magnetic field to save calls to getBField()
  m_currentBField = m_currentSensorInfo->getBField(0.5 * (startPoint + stopPoint));

  // Geant deposits energy in electrons?

  if (m_currentHit->getPDGcode() == 22 || trackLength2 <= 0.01 * Unit::um * Unit::um) {
    //Photons deposit the energy at the end of their step
    driftCharge(stopPoint, m_currentHit->getElectrons());
  } else {
    //Otherwise, split into segments of (default) max. 5µm and
    //drift the charges from the center of each segment
    // MiP in Si: 80 e / mu
    auto segments = m_currentHit->getElectronsConstantDistance(info.getSegmentLength());
    double lastFraction {0};
    double lastElectrons {0};
    double sume{0};

    for (auto& segment : segments) {

      //Simhit returns step fraction and cumulative electrons. We want the
      //center of these steps and electrons in this step

      const double f = (segment.first + lastFraction) * 0.5;

      const double e = segment.second - lastElectrons;
      sume += e;

      //Update last values
      std::tie(lastFraction, lastElectrons) = segment;

      stopPoint.SetXYZ(startPoint.x() + f * dx,
                       startPoint.y() + f * dy,
                       startPoint.z() + f * dz);

      driftCharge(stopPoint, e);

    } // drift segments

    //if( m_currentHit->getElectrons() > 65e3 ) cout << "  STL simHit q " << m_currentHit->getElectrons() << ", sume " << sume << endl; // OK

  } // particle

} // process


void STLDigitizerModule::driftCharge(const ROOT::Math::XYZVector& r, double electrons)
{
  const SensorInfo& info = *m_currentSensorInfo;

  Sensor& sensor = *m_currentSensor;

  double distAlongEfield = r.z() + 0.5 * info.getThickness(); // [cm?] local coord, z up from mid sensor  sign? flipped?

  // Two configurations: with default B field (B~1.5T) and B=0T

  // BField.y(): local y is global z
  double lorentzShift = fabs(m_currentBField.y()) > Unit::T ? info.getTanLorentzAngle() * distAlongEfield : 0;

  // diffusion: D = mobility * kT/e [cm^2/s]
  // e mobility in Si: 1400 cm^2/Vs
  // kT/q = 0.025 at 300 K
  // => D = 35 cm^2/s for e in Si at 300K = 35e-9 cm^2/ns

  // rms = 2*sqrt( D * t )
  // t = dist/vdrift

  // thickness is ativeH
  double Eback = (fabs(info.getBackVoltage()) - fabs(info.getVdepletion())) / info.getThickness();
  double Efrnt = (fabs(info.getBackVoltage()) + fabs(info.getVdepletion())) / info.getThickness();
  double Efield = Eback + distAlongEfield * (Efrnt - Eback); // linear field = constant doping

  // 80V/0.0200 cm = 4 kV/cm

  // 11.5.2026  info.getBackVoltage() wrong unit: 80e-9
  // must read as double without unit in stl/geometry/src/GeoSTLCreator.cc

  //double mob - info.getElectronMobility(E); // stl/geometry/src/SensorInfo.cc  needs temperature
  double mob = 1400; // e mobility in Si: 1400 cm^2/Vs

  double vdrift = mob * Efield; // 5.6e6 cm/s just below saturation of 10^7 cm/s
  double tdrift = fabs(distAlongEfield) / vdrift; // [s]
  double sigmaDiffus = 2 * sqrt(info.getCloudSize() *  tdrift);     // [cm] factor 2 for left and right diffusion
  /*
  cout
    << "  V " << info.getBackVoltage()
    << ", thick " << info.getThickness()
    << ", Efield " << Efield << " V/cm"
    << ", drift dist " << distAlongEfield << " cm"
    << ", drift time " << tdrift*1e9 << " ns"
    << ", diffusion " << sigmaDiffus*1e4 << " mu"
    << endl;
  */
  int nGroups = (int)(electrons / info.getElectronGroupSize()) + 1; // 400e / group = Mip in 5 mu
  double groupCharge = electrons / nGroups;

  while (nGroups--) {

    double du = gRandom->Gaus(0.0, sigmaDiffus), dv = gRandom->Gaus(0.0, sigmaDiffus);
    double uPos = r.x() + du + lorentzShift;
    double vPos = r.y() + dv;

    int iu = info.getUCellID(uPos, vPos, 1);
    int iv = info.getVCellID(vPos, 1);

    sensor[Digit(iu, iv)].add(groupCharge, m_currentParticle, m_currentTrueHit);

  } // groups

} // drift


void STLDigitizerModule::addNoiseDigits()
{
  for (Sensors::value_type& sensor : m_sensors) {

    Sensor& s = sensor.second;

    //Calculate the number of pixels on an empty sensor which will exceed the noise cut
    const SensorInfo& info =
      dynamic_cast<const SensorInfo&>(VXD::GeoCache::getInstance().getSensorInfo(sensor.first));

    if (!info.getApplyElectronicEffects()) return;

    int nU = info.getUCells();
    int nV = info.getVCells();
    int nPixels = gRandom->Poisson(info.getNoiseFraction() * nU * nV);

    // Existing digits will get noise in STLDIgitizer::AddNoise.
    // Here we add zero charge to nPixels digits.
    // In part, this will create some new zero-charge digits.
    // If we happen to select an existing (fired) digit, it remains unchanged.

    for (int i = 0; i < nPixels; ++i) {
      Digit d(gRandom->Integer(nU), gRandom->Integer(nV));
      s[d].add(0.0);
    }

  } // sensors

} // addNoise


void STLDigitizerModule::saveDigits()
{
  StoreArray<MCParticle> storeMCParticles(m_storeMCParticlesName);
  StoreArray<STLTrueHit> storeTrueHits(m_storeTrueHitsName);
  StoreArray<STLDigit> storeDigits(m_storeDigitsName);
  RelationArray relDigitMCParticle(storeDigits, storeMCParticles,
                                   m_relDigitMCParticleName);
  RelationArray relDigitTrueHit(storeDigits, storeTrueHits,
                                m_relDigitTrueHitName);

  for (Sensors::value_type& sensor : m_sensors) {

    auto sensorID = sensor.first;

    const SensorInfo& info =
      dynamic_cast<const SensorInfo&>(VXD::GeoCache::getInstance().getSensorInfo(sensorID));

    for (Sensor::value_type& digitAndValue : sensor.second) {

      const Digit& d = digitAndValue.first;
      const DigitValue& v = digitAndValue.second; // [e]

      // Check if the readout digit is coming from a masked or dead area
      // if (STL::STLPixelMasker::getInstance().pixelDead(sensorID, d.u(), d.v())
      //     || !STL::STLPixelMasker::getInstance().pixelOK(sensorID, d.u(), d.v())) {
      //   continue;
      // }

      double charge = addNoise(info, v.charge());   // [e]

      //Signal processing:

      if (info.getApplyBinaryReadout()) { // not for STL
        if (charge < info.getBinaryHitThreshold()) continue;
        charge = 1.0;
      } else {
        if (m_useTotCalibration) { // false
          // Apply ToT testbeam calibration
          double chargeDac = m_cce * charge / m_tot2Dac;
          double y = m_totCalibrationA * chargeDac + m_totCalibrationB - m_totCalibrationC / (chargeDac - m_totCalibrationT);
          if (y < 0 || charge <= info.getBinaryHitThreshold()) charge = 0;
          else charge = y;
        } else {
          // Remove threshold in electrons: DP wrong! if charge > threshold, there is no loss
          //charge -= info.getChargeThreshold() * info.getElectronToADU();

          if (charge < info.getChargeThreshold()) continue;  // 500 e

          // Amplifiy and digitize charge
          // unsigned short = 16 bit = 65535
          charge = round(charge / info.getElectronToADU());   // deka

        } // analog

        // Clipping at 65565 for unsigned short
        charge = fmin(charge, info.getMaxADUCode());

      } // digital

      //Add the digit to datastore:

      int digIndex = storeDigits.getEntries();
      // stl/dataobjects/include/STLDigit.h
      // charge as unsigned short < 65536
      storeDigits.appendNew(STLDigit(sensorID, d.u(), d.v(), int(charge)));

      //cout << "STL storeDigit " << setw(5) << sensorID.getID() << setw(7) << int(charge) << endl;

      //If the digit has any relations to MCParticles, add the Relation

      if (v.particles().size() > 0)
        relDigitMCParticle.add(digIndex,
                               v.particles().begin(),
                               v.particles().end());

      //If the digit has any truehits to TrueHit, add the Relation

      if (v.truehits().size() > 0)
        relDigitTrueHit.add(digIndex,
                            v.truehits().begin(),
                            v.truehits().end());

    } // digits

  } // sensors

} // saveDigits


double STLDigitizerModule::addNoise(const SensorInfo& info, double charge)
{
  if (charge <= 0) {
    //This is a noise Pixel,
    if (info.getApplyBinaryReadout()) { // STL: off
      // Add a charge above binary threshold
      charge = 1.1 * info.getBinaryHitThreshold();
    } else {
      // Add charge above threshold such that
      // after analog to digital conversion we are above the digital threshold
      charge = 1.1 * info.getChargeThreshold() * info.getElectronToADU();
    }
  } else {
    if (info.getApplyPoissonSmearing()) {
      // For big charge assume Gaussian distr.
      if (charge > 400)
        charge = gRandom->Gaus(charge, sqrt(charge));
      else
        // Otherwise Poisson distr.
        charge = gRandom->Poisson(charge);
    }

    if (info.getApplyElectronicEffects())
      charge += gRandom->Gaus(0, info.getElectronicNoise());

  } // hit

  return charge;

} // addNoise
