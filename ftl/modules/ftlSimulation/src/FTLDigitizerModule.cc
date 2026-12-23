/**************************************************************************
 * basf2 (Belle II Analysis Software Framework)                           *
 * Author: The Belle II Collaboration                                     *
 *                                                                        *
 * See git log for contributors and copyright holders.                    *
 * This file is licensed under LGPL-3.0, see LICENSE.md.                  *
 **************************************************************************/

#include <ftl/modules/ftlSimulation/FTLDigitizerModule.h>
#include <vxd/geometry/GeoCache.h>
#include <vxd/geometry/GeoTools.h>
#include <ftl/geometry/SensorInfo.h>

#include <framework/logging/Logger.h>
#include <framework/gearbox/Unit.h>
#include <framework/gearbox/Const.h>
#include <framework/datastore/DataStore.h>
#include <framework/datastore/StoreArray.h>
#include <framework/datastore/RelationArray.h>
#include <framework/datastore/RelationIndex.h>

#include <mdst/dataobjects/MCParticle.h>
#include <ftl/dataobjects/FTLTrueHit.h>
#include <ftl/dataobjects/FTLDigit.h>
#include <algorithm>
#include <cmath>

#include <TRandom.h>
#include <TMath.h>

using namespace std;
using namespace Belle2;
using namespace Belle2::FTL;

//-----------------------------------------------------------------
//                 Register the Module
//-----------------------------------------------------------------
REG_MODULE(FTLDigitizer);

//-----------------------------------------------------------------
//                 Implementation
//-----------------------------------------------------------------

FTLDigitizerModule::FTLDigitizerModule() :
  Module()
{
  //Set module properties
  setDescription("Digitize FTLSimHits");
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
  addParam("DoubleHitResolution", m_doubleHitResolution,
           "Minimum time in ns between two deposits in one pixel to be recorded as separate hits. "
           "Closer deposits pile up: their charge is added and the hit keeps the time of the threshold crossing. "
           "With 0 (default) every deposit with its own time (SimHit) gives its own digit and the pile-up is left "
           "to the clustering. Keep it equal to the doubleHitResolution of the FTLDigitSorter, which applies the "
           "same rule to BG overlay digits.",
           0.0);



  m_currentSensor = nullptr;
}

void FTLDigitizerModule::initialize()
{
  //Register output collections
  StoreArray<FTLDigit> storeDigits(m_storeDigitsName);
  storeDigits.registerInDataStore();
  StoreArray<MCParticle> storeParticles(m_storeMCParticlesName);
  storeDigits.registerRelationTo(storeParticles);
  StoreArray<FTLTrueHit> storeTrueHits(m_storeTrueHitsName);
  storeDigits.registerRelationTo(storeTrueHits);


  //Set default names for the relations
  m_relMCParticleSimHitName = DataStore::relationName(
                                DataStore::arrayName<MCParticle>(m_storeMCParticlesName),
                                DataStore::arrayName<FTLSimHit>(m_storeSimHitsName));
  m_relTrueHitSimHitName = DataStore::relationName(
                             DataStore::arrayName<FTLTrueHit>(m_storeTrueHitsName),
                             DataStore::arrayName<FTLSimHit>(m_storeSimHitsName));
  m_relDigitMCParticleName = DataStore::relationName(
                               DataStore::arrayName<FTLDigit>(m_storeDigitsName),
                               DataStore::arrayName<MCParticle>(m_storeMCParticlesName));
  m_relDigitTrueHitName = DataStore::relationName(
                            DataStore::arrayName<FTLDigit>(m_storeDigitsName),
                            DataStore::arrayName<FTLTrueHit>(m_storeTrueHitsName));

  B2DEBUG(20, "FTLDigitizer Parameters (in system units, *=calculated +=set in xml):");
  B2DEBUG(20,
          " -->  MCParticles:        " << DataStore::arrayName<MCParticle>(m_storeMCParticlesName));
  B2DEBUG(20,
          " -->  SimHits:            " << DataStore::arrayName<FTLSimHit>(m_storeSimHitsName));
  B2DEBUG(20,
          " -->  Digits:             " << DataStore::arrayName<FTLDigit>(m_storeDigitsName));
  B2DEBUG(20,
          " -->  TrueHits:           " << DataStore::arrayName<FTLTrueHit>(m_storeTrueHitsName));
  B2DEBUG(20, " -->  MCSimHitRel:        " << m_relMCParticleSimHitName);
  B2DEBUG(20, " -->  DigitMCRel:         " << m_relDigitMCParticleName);
  B2DEBUG(20, " -->  TrueSimRel:         " << m_relTrueHitSimHitName);
  B2DEBUG(20, " -->  DigitTrueRel:       " << m_relDigitTrueHitName);
}

void FTLDigitizerModule::beginRun()
{
  //Fill map with all possible sensors This is too slow to be done every event so
  //we fill it once and only clear the content of the sensors per event, not
  //the whole map.
  // NOTE: Some VXDIDs will be added to the map on the way if we have multiple
  // frames, but they will stay and will be cleared appropriately, so this is not
  // a problem, and after a few events the performance will stabilize.
  m_sensors.clear();
  VXD::GeoCache& geo = VXD::GeoCache::getInstance();
  for (VxdID layer : geo.getLayers(SensorInfo::FTL)) {
    for (VxdID ladder : geo.getLadders(layer)) {
      for (VxdID sensor : geo.getSensors(ladder)) {
        m_sensors[sensor] = Sensor();
      }
    }
  }
}

void FTLDigitizerModule::event()
{

  //Clear sensors and process SimHits
  for (Sensors::value_type& sensor : m_sensors) {
    sensor.second.clear();
  }
  m_currentSensor = nullptr;
  m_currentSensorInfo = nullptr;
  //Clear return value
  setReturnValue(0);

  StoreArray<MCParticle> storeMCParticles(m_storeMCParticlesName);
  StoreArray<FTLSimHit> storeSimHits(m_storeSimHitsName);
  StoreArray<FTLTrueHit> storeTrueHits(m_storeTrueHitsName);

  RelationArray mcParticlesToSimHits(storeMCParticles, storeSimHits,
                                     m_relMCParticleSimHitName);
  RelationArray mcParticlesToTrueHits(storeMCParticles, storeTrueHits); // not used here
  RelationArray trueHitsToSimHits(storeTrueHits, storeSimHits,
                                  m_relTrueHitSimHitName);

  StoreArray<FTLDigit> storeDigits(m_storeDigitsName);
  storeDigits.clear();

  RelationArray relDigitMCParticle(storeDigits, storeMCParticles,
                                   m_relDigitMCParticleName);
  relDigitMCParticle.clear();

  RelationArray relDigitTrueHit(storeDigits, storeTrueHits,
                                m_relDigitTrueHitName);
  relDigitTrueHit.clear();

  unsigned int nSimHits = storeSimHits.getEntries();
  if (nSimHits == 0)
    return;

  RelationIndex<MCParticle, FTLSimHit> relMCParticleSimHit(storeMCParticles,
                                                           storeSimHits, m_relMCParticleSimHitName);
  RelationIndex<FTLTrueHit, FTLSimHit> relTrueHitSimHit(storeTrueHits,
                                                        storeSimHits, m_relTrueHitSimHitName);

  //Check sensor info and set pointers to current sensor
  for (unsigned int i = 0; i < nSimHits; ++i) {
    m_currentHit = storeSimHits[i];
    if (!m_currentHit->getElectrons()) continue;
    const RelationIndex<MCParticle, FTLSimHit>::Element* mcRel =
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
          "Could not find MCParticle which produced FTLSimhit " << i);
      m_currentParticle = -1;
    }
    const RelationIndex<FTLTrueHit, FTLSimHit>::Element* trueRel =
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
        B2FATAL(
          "SensorInformation for Sensor " << sensorID << " not found, make sure that the geometry is set up correctly");
      m_currentSensor = &m_sensors[sensorID];
      B2DEBUG(20, "Sensor Parameters for Sensor " << sensorID << ": " << endl
              << " --> Width:        " << m_currentSensorInfo->getWidth() << endl
              << " --> Length:       " << m_currentSensorInfo->getLength() << endl
              << " --> uPitch:       " << m_currentSensorInfo->getUPitch() << endl
              << " --> vPitch        " << m_currentSensorInfo->getVPitch(-m_currentSensorInfo->getLength() / 2.0)
              << ", " << m_currentSensorInfo->getVPitch(m_currentSensorInfo->getLength() / 2.0) << endl
              << " --> Thickness:    " << m_currentSensorInfo->getThickness() << endl
              << " --> BulkDoping:   " << m_currentSensorInfo->getBulkDoping() << endl
              << " --> BackVoltage:  " << m_currentSensorInfo->getBackVoltage() << endl
              << " --> TopVoltage:   " << m_currentSensorInfo->getTopVoltage() << endl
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
              << " --> TimingResolution:      " << m_currentSensorInfo->getTimingResolution() << endl
              << " --> X0average:              " << m_currentSensorInfo->getX0average() << endl
              << " --> TanLorentzAngle:        " << m_currentSensorInfo->getTanLorentzAngle() << endl
              << " --> Integration time:       " << m_currentSensorInfo->getIntegrationEnd() - m_currentSensorInfo->getIntegrationStart() <<
              endl);
    }
    B2DEBUG(10,
            "Processing hit " << i << " in Sensor " << sensorID << ", related to MCParticle " << m_currentParticle);
    processHit();
  }

  addNoiseDigits();
  saveDigits();
  //Return number of created digits
  setReturnValue(storeDigits.getEntries());
}

void FTLDigitizerModule::processHit()
{
  const SensorInfo& info = *m_currentSensorInfo;
  float currentHitTime = m_currentHit->getGlobalTime();
  if (info.getApplyIntegrationWindow()) {
    //Ignore a hit which is outside of the active time
    //float currentHitTime = m_currentHit->getGlobalTime();
    double m_ftlIntegrationTime = info.getIntegrationEnd() - info.getIntegrationStart();
    if (currentHitTime
        <  -0.5 * m_ftlIntegrationTime
        || currentHitTime
        > 0.5 * m_ftlIntegrationTime)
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

  if (m_currentHit->getPDGcode() == 22 || trackLength2 <= 0.01 * Unit::um * Unit::um) {
    //Photons deposit the energy at the end of their step
    //driftCharge(stopPoint, m_currentHit->getElectrons());
    driftCharge(stopPoint, m_currentHit->getElectrons(), currentHitTime);
  } else {
    //Otherwise, split into segments of (default) max. 5µm and
    //drift the charges from the center of each segment
    auto segments = m_currentHit->getElectronsConstantDistance(info.getSegmentLength());
    double lastFraction {0};
    double lastElectrons {0};

    for (auto& segment : segments) {
      //Simhit returns step fraction and cumulative electrons. We want the
      //center of these steps and electrons in this step
      const double f = (segment.first + lastFraction) * 0.5;
      const double e = segment.second - lastElectrons;
      //Update last values
      std::tie(lastFraction, lastElectrons) = segment;

      //And drift charge from that position
      stopPoint.SetXYZ(startPoint.x() + f * dx, startPoint.y() + f * dy, startPoint.z() + f * dz);
      driftCharge(stopPoint, e, currentHitTime);
    }
  }
}

inline double pol3(double x, const double* c)
{
  return c[0] + x * (c[1] + x * (c[2] + x * c[3]));
};

void FTLDigitizerModule::driftCharge(const ROOT::Math::XYZVector& r, double electrons, double time)
{

  //Get references to current sensor/info for ease of use
  const SensorInfo& info = *m_currentSensorInfo;
  Sensor& sensor = *m_currentSensor;

  // Rounding can put a position on the sensor surface slightly outside of the sensor: the drift distance cannot be negative
  double distAlongEfield = std::max(0.0, r.z() + (info.getThickness() / 2));
  // Two configurations: with default B field (B~1.5T) and B=0T
  double lorentzShift = fabs(m_currentBField.y()) > Unit::T ? info.getTanLorentzAngle() * distAlongEfield : 0;
  double sigmaDiffus = sqrt(info.getCloudSize() *  distAlongEfield);

  int nGroups = (int)(electrons / info.getElectronGroupSize()) + 1;
  double groupCharge = electrons / nGroups;
  while (nGroups--) {
    double du = gRandom->Gaus(0.0, sigmaDiffus), dv = gRandom->Gaus(0.0, sigmaDiffus);
    double uPos = r.x() + du + lorentzShift;
    double vPos = r.y() + dv;

    // Timing resolution is a property of the pixel front-end: it is applied
    // ONCE per digit in saveDigits(), not per drifted electron group.
    // (Per-group smearing + min() accumulation biased digit times low by
    // ~1.5-2 sigma, the expected minimum of N independent Gaussians.)

    // Cloud is not trapped, save it anyway into the closest pixel
    int iu = info.getUCellID(uPos, vPos, 1), iv = info.getVCellID(vPos, 1);
    sensor[Digit(iu, iv)].add(groupCharge, time, m_currentParticle, m_currentTrueHit);
  }

}


double FTLDigitizerModule::addNoise(const SensorInfo& info, double charge)
{
  if (charge <= 0) {
    //This is a noise Pixel,
    if (info.getApplyBinaryReadout()) {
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
      if (charge > (1000. * Unit::e))
        charge = gRandom->Gaus(charge, sqrt(charge));
      else
        // Otherwise Poisson distr.
        charge = gRandom->Poisson(charge);
    }
    if (info.getApplyElectronicEffects()) {
      charge += gRandom->Gaus(0., info.getElectronicNoise());
    }
  }
  return charge;
}

void FTLDigitizerModule::addNoiseDigits()
{
  for (Sensors::value_type& sensor : m_sensors) {
    Sensor& s = sensor.second;

    //Calculate the number of pixels on an empty sensor which will exceed the noise cut
    const SensorInfo& info =
      dynamic_cast<const SensorInfo&>(VXD::GeoCache::getInstance().getSensorInfo(sensor.first));

    if (!info.getApplyElectronicEffects()) {continue;}

    int nU = info.getUCells();
    int nV = info.getVCells();
    int nPixels = gRandom->Poisson(info.getNoiseFraction() * nU * nV);

    // Existing digits will get noise in FTLDIgitizer::AddNoise.
    // Here we add zero charge to nPixels digits.
    // In part, this will create some new zero-charge digits.
    // If we happen to select an existing (fired) digit, it remains unchanged.
    for (int i = 0; i < nPixels; ++i) {
      Digit d(gRandom->Integer(nU), gRandom->Integer(nV));
      // Noise carries no timing information: it piles up on an existing hit or
      // becomes a hit with time c_noTime
      s[d].add(0.0);
    }
  }
}



void FTLDigitizerModule::saveDigits()
{
  StoreArray<MCParticle> storeMCParticles(m_storeMCParticlesName);
  StoreArray<FTLTrueHit> storeTrueHits(m_storeTrueHitsName);
  StoreArray<FTLDigit> storeDigits(m_storeDigitsName);
  RelationArray relDigitMCParticle(storeDigits, storeMCParticles,
                                   m_relDigitMCParticleName);
  RelationArray relDigitTrueHit(storeDigits, storeTrueHits,
                                m_relDigitTrueHitName);


  for (Sensors::value_type& sensor : m_sensors) {
    auto sensorID = sensor.first;
    const SensorInfo& info =
      dynamic_cast<const SensorInfo&>(VXD::GeoCache::getInstance().getSensorInfo(sensorID));
    // Charge in electrons at which the discriminator fires: it defines the leading edge (time) of a hit
    const double threshold = (info.getApplyBinaryReadout() || m_useTotCalibration) ?
                             info.getBinaryHitThreshold() : info.getChargeThreshold() * info.getElectronToADU();
    for (Sensor::value_type& digitAndValue : sensor.second) {
      const Digit& d = digitAndValue.first;

      // Check if the readout digit is coming from a masked or dead area
      // if (FTL::FTLPixelMasker::getInstance().pixelDead(sensorID, d.u(), d.v())
      //     || !FTL::FTLPixelMasker::getInstance().pixelOK(sensorID, d.u(), d.v())) {
      //   continue;
      // }

      // One digit per hit the front-end can resolve in this pixel
      for (const Pulse& pulse : digitAndValue.second.pulses(m_doubleHitResolution, threshold)) {
        //Add Noise where applicable
        double charge = addNoise(info, pulse.charge);
        // Apply the front-end timing resolution once per hit to its leading edge
        double time = pulse.time();
        if (hasTime(time)) {
          time += gRandom->Gaus(0.0, info.getTimingResolution());
        }

        //Signal processing
        if (info.getApplyBinaryReadout()) {
          if (charge < info.getBinaryHitThreshold()) continue;
          else charge = 1.0;
        } else {
          if (m_useTotCalibration) {
            // Apply ToT testbeam calibration
            double chargeDac = m_cce * charge / m_tot2Dac;
            double y = m_totCalibrationA * chargeDac + m_totCalibrationB - m_totCalibrationC / (chargeDac - m_totCalibrationT);
            if (y < 0 || charge <= info.getBinaryHitThreshold()) charge = 0;
            else charge = y;
          } else {
            // Remove threshold in electrons
            charge -= info.getChargeThreshold() * info.getElectronToADU();

            // Check if under threshold
            if (charge < 0) continue;

            // Amplifiy and digitize charge
            charge = round(charge / info.getElectronToADU());
          }
          // The ADC saturates at its maximum code
          charge = std::min(charge, static_cast<double>(info.getMaxADUCode()));
        }

        //Add the digit to datastore
        int digIndex = storeDigits.getEntries();
        storeDigits.appendNew(FTLDigit(sensorID, d.u(), d.v(), charge, time));

        //If the digit has any relations to MCParticles, add the Relation
        if (pulse.particles.size() > 0) {
          relDigitMCParticle.add(digIndex, pulse.particles.begin(), pulse.particles.end());
        }
        //If the digit has any truehits to TrueHit, add the Relation
        if (pulse.truehits.size() > 0) {
          relDigitTrueHit.add(digIndex, pulse.truehits.begin(), pulse.truehits.end());
        }
      }
    }
  }
}


std::vector<Pulse> DigitValue::pulses(double doubleHitResolution, double threshold) const
{
  std::vector<Pulse> hits;
  // The deposits are ordered in time, the ones without time (noise) come last
  for (const auto& timeAndDeposit : m_deposits) {
    const double time = timeAndDeposit.first;
    const Deposit& deposit = timeAndDeposit.second;
    // The front-end resolves a deposit as a new hit only if the signal of the previous
    // deposit is over, i.e. it arrives at least doubleHitResolution later.
    if (hits.empty() || (hasTime(time) && time - hits.back().lastTime >= doubleHitResolution)) {
      hits.emplace_back();
      hits.back().firstTime = time;
    }
    Pulse& hit = hits.back();
    hit.charge += deposit.charge;
    for (const auto& particle : deposit.particles) hit.particles[particle.first] += particle.second;
    for (const auto& truehit : deposit.truehits) hit.truehits[truehit.first] += truehit.second;
    if (hasTime(time)) {
      hit.lastTime = time;
      // Leading edge: the first time the piled-up charge is above threshold
      if (!hasTime(hit.thresholdTime) && hit.charge >= threshold) hit.thresholdTime = time;
    }
  }
  return hits;
}


